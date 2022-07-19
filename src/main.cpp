#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/helper/BackTrace.h>
#include <thread>

int main(int argc, char* argv[]) {
    if (argc!=2) {
        std::cerr << "Error you need to specify only one argument which is the flow scene" << std::endl;
        return 1;
    }

    ros2::flow::helper::BackTrace::autodump();

//    ros2::flow::Context::SPtr context(new ros2::flow::Context());
    std::vector<ros2::flow::BaseObject::SPtr> objects;

    if (! ros2::flow::helper::XmlLoader::loadXML(argv[1],objects)) {
        std::cerr << "FILE NOT LOADED" << std::endl;
        return 1;
    }

    //key listener thread
    new std::thread([=]() {
        char c=0;
        while (c != 'q') c = getchar();

        ros2::flow::helper::Scheduler::stop();
    });

    ros2::flow::helper::Scheduler::start();



}

