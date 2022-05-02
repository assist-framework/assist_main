#include <regex>
//#include <rclcpp/rclcpp.hpp>
#include <tinyxml/tinyxml.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/Scheduler.h>
#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <memory>
#include <thread>
#include <ros2/flow/Context.h>

class Context : public ros2::flow::Context {
public:
//    ParametersClass() {
//        std::shared_ptr<rclcpp::Node> params = std::make_shared<rclcpp::Node>("parameter_node");

//        params->declare_parameter<std::string>("scene", "");
//        params->get_parameter("scene", scene);

//        params->declare_parameter<std::string>("name", "ros2_main");
//        params->get_parameter("name", name);
//    }

    ros2::flow::BaseObject::SPtr getObject(std::string name) override {
        for (unsigned i=0;i<m_objects.size();i++) {
            if (m_objects[i]->getName() == name) return m_objects[i];
        }
        return NULL;
    }

    void addObject(ros2::flow::BaseObject::SPtr obj) {
        m_objects.push_back(obj);
    }

private:
    std::vector<std::shared_ptr<ros2::flow::BaseObject> > m_objects;
};



static bool loadFromMemory(std::string filename,Context * context) {
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    ros2::flow::helper::FileRepository::setScenePath(filename);

    TiXmlElement * rootElement = doc.RootElement ();

    //load plugins
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        // get the name attribute of student
        if (std::string(e->Value()) == std::string("RequiredPlugin")) {
            ros2::flow::helper::FileRepository::load_plugin_filename(e->Attribute("plugin"));
        }

    }

    std::map<ros2::flow::BaseData *,std::string> linkToCreate;
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

        ros2::flow::BaseObjectDescription arg;
        arg.className = e->Value();
        if (e->Attribute("template")) arg.templateName = e->Attribute("template");

        std::map<std::string,std::string> datatolink; //dataname->linkpath
        for (const TiXmlAttribute * attr = e->FirstAttribute(); attr!=0; attr = attr->Next()) {
            if (std::string(attr->Name()) == "template") continue;

            if (attr->Value()[0] == '@') {
                datatolink[attr->Name()] = std::string(attr->Value()+1);
            } else {
                arg.setAttribute(attr->Name(),attr->Value());
            }
        }

//        for (auto it=datatolink.cbegin();it!=datatolink.cend();it++) {
//            std::cout << it->first << "->" << it->second << std::endl;
//        }

        ros2::flow::BaseObject::SPtr obj = ros2::flow::ObjectFactory::getInstance()->createObject(&arg);
        if (obj == NULL) {
            std::cerr << "Error cannot create object with type " << arg.className << std::endl;
            continue;
        }

        obj->init();

        context->addObject(obj);


        for (auto it=datatolink.cbegin();it != datatolink.cend(); it++) {
            std::string dataName = it->first;
            std::string link = it->second;

            // we create the link later since object may not be already created
            ros2::flow::BaseData * d = obj->findData(dataName);
            if (d == NULL) {
                std::cerr << "Cannot find data " << dataName << " to link in " << obj->getName() << std::endl;
            } else {
                linkToCreate[d] = link;
            }
        }
    }

    for (auto it=linkToCreate.begin();it!=linkToCreate.end();it++) {
        std::string link = it->second;
        std::regex regex("\\.");
        std::vector<std::string> objdata(std::sregex_token_iterator(link.begin(), link.end(), regex, -1),std::sregex_token_iterator());

        if (objdata.size() != 2) {
            std::cerr << "mal formated link " << link << std::endl;
            continue;
        }

        ros2::flow::BaseObject::SPtr object = context->getObject(objdata[0]);
        if (object == NULL) {
            std::cerr << "Destination object in link does not exists " << objdata[0] << std::endl;
            continue;
        }

        ros2::flow::BaseData * dsrc = object->findData(objdata[1].c_str());
        if (dsrc == NULL) {
            std::cerr << "Object " << objdata[0] << " does not have data named " << objdata[1] << std::endl;
            continue;
        }

        ros2::flow::BaseData * ddst = it->first;

        dsrc->addOutput(ddst);
    }

    return true;
}

int main(int argc, char* argv[]) {
    if (argc!=2) {
        std::cerr << "Error you need to specify only one argument which is the flow scene" << std::endl;
        return 1;
    }

    Context context;
    ros2::flow::Context::setRootContext(&context);

    if (! loadFromMemory(argv[1],&context)) {
        std::cerr << "FILE NOT LOADED" << std::endl;
        return 1;
    }

    bool running = true;

    //key listener thread
    new std::thread([&running]() {
        getchar();
        running = false;
    });

    while (running) {
        ros2::flow::helper::Scheduler::process_event();
    }

    ros2::flow::helper::Scheduler::cleanup();
}

