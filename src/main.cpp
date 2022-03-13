#include <rclcpp/rclcpp.hpp>
#include <ros2lib/Node.h>
#include <extlibs/tinyxml/tinyxml.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/core/ObjectFactory.h>

class ParametersClass {
  public:
    ParametersClass() {
        std::shared_ptr<rclcpp::Node> params = std::make_shared<rclcpp::Node>("parameter_node");

        params->declare_parameter<std::string>("scene", "");
        params->get_parameter("scene", scene);

        params->declare_parameter<std::string>("name", "ros2_main");
        params->get_parameter("name", name);
    }

    std::string scene;
    std::string name;
};

static bool loadFromMemory(std::string filename,std::vector<std::shared_ptr<sofa::core::objectmodel::BaseObject> > & objects) {
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    TiXmlElement* rootElement =  doc.RootElement ();

    //load plugins
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        // get the name attribute of student
        if (std::string(e->Value()) == std::string("Plugin")) {
            sofa::helper::system::DataRepository.load_plugin_filename(e->Attribute("name"));
        }
    }

    //load components
    std::map<std::string,sofa::core::objectmodel::BaseData*> mapUid;
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        if (std::string(e->Value()) == std::string("Component")) {
            sofa::core::objectmodel::BaseObjectDescription arg;
            arg.className = e->Attribute("type");
            arg.templateName = e->Attribute("template");

            std::map<std::string,std::string> nameToId;
            for (TiXmlElement * d = e->FirstChildElement(); d != NULL; d = d->NextSiblingElement() ) {
                if (std::string(d->Value()) != std::string("Data")) {
                    std::cerr << "Error I should read a Data as child of component" << std::endl;
                    continue;
                }

                std::string name = d->Attribute("name");
                std::string value = d->Attribute("value");
                std::string id = d->Attribute("id");

                arg.setAttribute(name,value);
                nameToId[name]=id;
            }

            sofa::core::objectmodel::BaseObject::SPtr obj = sofa::core::ObjectFactory::getInstance()->createObject(&arg);
            if (obj == NULL) {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }

            obj->init();
            obj->bwdInit();


            objects.push_back(obj);

            for (auto it = obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData * d = *(it);
                std::string id = nameToId[d->getName()];
                mapUid[id] = d;
            }
        }
    }


    //load connections
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        if (std::string(e->Value()) == std::string("Connection")) {
            if (std::string(e->Attribute("in")).empty()) {
                std::cerr << "Connection must specify input id " << std::endl;
                continue;
            }

            if (std::string(e->Attribute("out")).empty()) {
                std::cerr << "Connection must specify input id " << std::endl;
                continue;
            }

            auto itIn = mapUid.find(e->Attribute("in"));
            auto itOut = mapUid.find(e->Attribute("out"));

            if (itIn == mapUid.end()) {
                std::cerr << "Cannot find datawidget with input " << e->Attribute("in") << std::endl;
                continue;
            }

            if (itOut == mapUid.end()) {
                std::cerr << "Cannot find datawidget with output " << e->Attribute("out") << std::endl;
                continue;
            }

            itOut->second->addOutput(itIn->second);
        }
    }

    return true;
}

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    ParametersClass params;

    std::shared_ptr<rclcpp::Node> main = std::make_shared<rclcpp::Node>(params.name);

    sofa::ros2lib::setMainNode(main.get());

    std::vector<std::shared_ptr<sofa::core::objectmodel::BaseObject> > objects;

    if (! loadFromMemory(params.scene,objects)) return 1;

    rclcpp::spin(main);
    rclcpp::shutdown();
}

