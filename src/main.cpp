#include <rclcpp/rclcpp.hpp>
#include <ros2lib/Loader.h>
#include <ros2lib/Node.h>
#include <sofa/core/objectmodel/Context.h>

#define Q(x) #x
#define QUOTE(x) Q(x)

using namespace std::chrono_literals;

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

class Context : public sofa::core::objectmodel::BaseContext {
public:

    void addObject(std::shared_ptr<sofa::core::objectmodel::BaseObject> obj, const sofa::type::Vector4 & /*rect*/) {
        m_objects.push_back(obj);
    }

    void clearScene() {
        m_objects.clear();
    }

    void setView(const sofa::type::Mat3x3d & /*M*/,const sofa::type::Vec4d & /*R*/) {}

    void createConnection(sofa::core::objectmodel::BaseData * in, sofa::core::objectmodel::BaseData * out) {
        out->addOutput(in);
    }

    const std::vector<std::shared_ptr<sofa::core::objectmodel::BaseObject> > & getObjects() const {
        return m_objects;
    }

private:
    std::vector<std::shared_ptr<sofa::core::objectmodel::BaseObject> > m_objects;
};


int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    ParametersClass params;

    std::shared_ptr<rclcpp::Node> main = std::make_shared<rclcpp::Node>(params.name);

    sofa::ros2lib::setMainNode(main.get());

    Context context;
    if (! ros2lib::Loader::loadFromMemory(params.scene,&context)) return 1;

    rclcpp::spin(main);
    rclcpp::shutdown();
}

