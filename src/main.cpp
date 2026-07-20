#include <assist/core/helper/Scheduler.h>
#include <assist/treeio/TreeIOParser.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/model/Context.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/FileRepository.h>
#include <iostream>
#include <fstream>


static void load_from_file(const std::string & filename) {
    auto parser = assist::treeio::TreeIOParserRegistry::getParserByFilename(filename);
    if (! parser) {
        std::cerr << "[LOADER] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cerr << "[LOADER] File " << filename << " does not exists";
        return;
    }

    auto root = parser->parse(file);

    if (!root) {
        std::cerr << "[LOADER] Cannot parse file " << filename << std::endl;
        return;
    }

    assist::core::Context::getRootContext()->clear();
    assist::core::helper::FileRepository::setScenePath(filename);
    if (! assist::treeio::TreeIOLoadFactory::invoke(assist::core::Context::getRootContext(),root.get())) {
        std::cerr << "[LOADER] Cannot load parsed file" << std::endl;
    }
    root->load_connections();


    //Last pass to initialize the datas
    // initializeDataFromXML(rootElement);
    assist::core::Context::getRootContext()->initContext();
}


int main(int argc, char* argv[]) {

    double stop_ml = 0;
    double timer_ml = 0;
    bool print_plugin = false;

    std::string filename;
    for (int i=1;i<argc;i++) {
        if (argv[i][0] == '-') {
            if (std::string(argv[i]) == std::string("-timer")) {
                i++;
                if(i>=argc) {
                    std::cerr << "You should specify a the number of millisecond for each time integration in integer. Ignoring this option." << std::endl;
                    continue;
                }
                timer_ml = std::stod(argv[i]);
            } else if (std::string(argv[i]) == std::string("-plugin")) {
                print_plugin = true;
            } else if (std::string(argv[i]) == std::string("-stop")) {
                i++;
                if(i>=argc) {
                    std::cerr << "You should specify a the number of millisecond" << std::endl;
                    continue;
                }
                stop_ml = std::stod(argv[i]);
            } else std::cout << "Unknown option " << argv[i] << std::endl;
        } else {
            filename = std::string(argv[i]);
        }
    }

    if (filename.empty()) {
        std::cerr << "Error you need to specify only one argument which is the flow scene" << std::endl;
        return 1;
    }

    assist::core::helper::BackTrace::autodump();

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

    if (print_plugin) {
        std::set<std::string> plugins;
        std::set<std::string> auto_loaded;
        std::set<std::string> internal_loaded;
        std::set<std::string> system_loaded;

        assist::core::helper::PluginRepository::getLoadedPlugins(plugins);
        assist::core::helper::PluginRepository::getAutoLoadedPlugins(auto_loaded);
        assist::core::helper::PluginRepository::getInternalLibs(internal_loaded);
        assist::core::helper::PluginRepository::getSystemLibs(system_loaded);

        std::cout << "LOADED PLUGINS == : " << std::endl;
        for (auto it = plugins.cbegin(); it != plugins.cend(); it++)
            std::cout << "---" << (*it).c_str() << std::endl;;

        std::cout << "AUTO LOADED PLUGINS == : " << std::endl;
        for (auto it = auto_loaded.cbegin(); it != auto_loaded.cend(); it++)
            std::cout << "---" << (*it).c_str() << std::endl;;

        std::cout << "INTERNAL LOADED PLUGINS == : " << std::endl;
        for (auto it = internal_loaded.cbegin(); it != internal_loaded.cend(); it++)
            std::cout << "----" << (*it).c_str() << std::endl;;

        std::cout << "OTHER LOADED PLUGINS == : " << std::endl;
        for (auto it = system_loaded.cbegin(); it != system_loaded.cend(); it++)
            std::cout << "----" << (*it).c_str() << std::endl;;

    }

//    if (timer_ml != 0) {
//        assist::core::helper::AdvancedTimer::setActivate(true);
//        assist::core::helper::Scheduler::addScheduler(&timer_ml, "printStat",[](){
//            std::cout << "I SHOULD PRINT STAT" << std::endl;
//        },timer_ml);
//    }

    if (stop_ml != 0) {
        assist::core::helper::Scheduler::addScheduler(&timer_ml, "stop",[stop_ml](){
            std::cout << "Stopping after " << stop_ml << " ms" << std::endl;
            assist::core::helper::Scheduler::stop();
            usleep(1000);
        },stop_ml);
    }

    assist::treeio::TreeIOParserRegistry::setLoad(&load_from_file);
    assist::treeio::TreeIOParserRegistry::load(filename);

    assist::core::helper::FileRepository::setScenePath(argv[1]);

    assist::core::helper::Scheduler::start();

    std::cout << "End main thread..." << std::endl;
    return 0;
}

