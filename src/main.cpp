#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/Context.h>
#include <stdio.h>
#include <string.h>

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
    assist::core::helper::BackTrace::autodump();

    if (! assist::core::helper::XmlLoader::loadXML(argv[1],assist::core::Context::getRootContext())) {
        std::cerr << "FILE NOT LOADED" << std::endl;
        return 1;
    }

//	if(argc>3)
//	{
//		assist::core::helper::Scheduler::executeLater([=]{
//			assist::core::helper::TimerScheduler* timeS = assist::core::Context::getRootContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>();
//			timeS->d_ellapsed.setValue(std::stoi(std::string(argv[3])));
//			timeS->d_printLog.setValue(true);
//			timeS->startScheduler();});
//	}


//    //key listener thread
//    new std::thread([=]() {
//        char c=0;
//        while (true)
//		{
//			c = getchar();
//			if(c=='q') break;
//			if(c == 's') assist::core::Context::getRootContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>()->toggleScheduler();
//		}

//        assist::core::helper::Scheduler::stop();
//    });

    assist::core::helper::Scheduler::start();

    std::cout << "End main thread..." << std::endl;
    return 0;
}

