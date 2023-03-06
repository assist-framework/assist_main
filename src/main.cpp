#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/helper/BackTrace.h>
#include <ros2/flow/Context.h>
#include <thread>

int main(int argc, char* argv[]) {
    if (argc<2) {
        std::cerr << "Error you need to specify only one argument which is the flow scene" << std::endl;
        return 1;
    }
	if (argc>2)
	{
		if (strcmp("-s", argv[2]))
		{
			std::cerr << "Option " << argv[2]
					  << " unknown. To set the AdvancedTimer log, use -s option followed by the number of millisecond for each time integration in integer"
					  << std::endl;
			return 1;
		}
		else if(argc == 3)
		{
			std::cerr
					<< "You should specify a the number of millisecond for each time integration in integer. Ignoring this option."
					<< std::endl;
			return 1;
		}
	}
    ros2::flow::helper::BackTrace::autodump();

    if (! ros2::flow::helper::XmlLoader::loadXML(argv[1],ros2::flow::Context::getRootContext())) {
        std::cerr << "FILE NOT LOADED" << std::endl;
        return 1;
    }

	if(argc>3)
	{
		ros2::flow::helper::Scheduler::executeAsync([=]{
			ros2::flow::helper::TimerScheduler* timeS = ros2::flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::helper::TimerScheduler>();
			timeS->d_ellapsed.setValue(std::stoi(std::string(argv[3])));
			timeS->d_printLog.setValue(true);
			timeS->startScheduler();});

	}


    //key listener thread
    new std::thread([=]() {
        char c=0;
        while (true)
		{
			c = getchar();
			if(c=='q') break;
			if(c == 's') ros2::flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::helper::TimerScheduler>()->toggleScheduler();
		}

        ros2::flow::helper::Scheduler::stop();
    });

    ros2::flow::helper::Scheduler::start();

    std::cout << "End main thread..." << std::endl;
    return 0;
}

