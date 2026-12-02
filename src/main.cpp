#include <assist/core/helper/Scheduler.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/model/Context.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/FileRepository.h>
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include <cstdlib>

using namespace assist::ast;

static void load_from_file(const std::string & filename) {
    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (! parser) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cerr << "[AST] File " << filename << " does not exists";
        return;
    }

    auto root = AstRootElement::create();
    if (! parser->read(file,root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return;
    }

    assist::core::RootContext::getRootContext()->clear();
    assist::core::helper::FileRepository::setScenePath(filename);
    if (! AstLoadFactory::invoke(assist::core::RootContext::getRootContext(),root.get())) {
        std::cerr << "[AST] Cannot load parsed file" << std::endl;
    }
}


int main(int argc, char* argv[]) {

    double stop_ml = 0;
    double timer_ml = 0;
    bool print_plugin = false;
    unsigned scene_steps = 0;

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
            } else if (std::string(argv[i]) == std::string("-scene-steps")) {
                i++;
                if (i >= argc) {
                    std::cerr << "You should specify a positive scene step count" << std::endl;
                    return 2;
                }
                scene_steps = std::stoul(argv[i]);
                if (scene_steps == 0) {
                    std::cerr << "Scene step count must be positive" << std::endl;
                    return 2;
                }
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
//			assist::core::helper::TimerScheduler* timeS = assist::core::RootContext::getRootContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>();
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
//			if(c == 's') assist::core::RootContext::getRootContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>()->toggleScheduler();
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
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        },stop_ml);
    }

    AstParserRegistry::setLoad(&load_from_file);
    AstParserRegistry::load(filename);

    assist::core::helper::FileRepository::setScenePath(argv[1]);

    // In a scene test, completion means that a simulation callback actually
    // ran the requested number of times. Time-limited runs cannot prove this.
    const auto simulation_callback = [](const std::string & name) {
        return name == "RTScheduler" || name == "SofaAnimate" ||
               name == "SofaBenchmark" || name == "SofaStandaloneAutostart" ||
               name.rfind("MLScheduler", 0) == 0;
    };
    if (scene_steps != 0) {
        bool found = false;
        for (const auto & [key, data] : assist::core::helper::Scheduler::getData())
            found |= simulation_callback(data.m_name);
        if (!found) {
            std::cerr << "[SCENE TEST] No simulation scheduler registered" << std::endl;
            return 2;
        }
        assist::core::helper::Scheduler::addScheduler(&scene_steps, "SceneTestStop", [&] {
            for (const auto & [key, data] : assist::core::helper::Scheduler::getData())
                if (key != &scene_steps && simulation_callback(data.m_name) && data.m_nexec >= scene_steps) {
                    assist::core::helper::Scheduler::stop();
                    break;
                }
        });
    }

    assist::core::helper::Scheduler::start();

    if (scene_steps != 0) {
        for (const auto & [key, data] : assist::core::helper::Scheduler::getData())
            if (key != &scene_steps && simulation_callback(data.m_name) && data.m_nexec >= scene_steps) {
                std::cout << "ASSIST_SCENE_TEST steps=" << scene_steps
                          << " callback=" << data.m_name << std::endl;
                std::cout << "End main thread..." << std::endl;
                return 0;
            }
        // A SofaRoot may stop the scheduler from inside its own step and
        // unregister that callback during cleanup. In that case the caller
        // must verify SofaRoot's ASSIST_BENCHMARK step marker instead.
        if (std::getenv("ASSIST_BENCHMARK_STEPS"))
            return 0;
        std::cerr << "[SCENE TEST] Simulation callback did not complete "
                  << scene_steps << " step(s)" << std::endl;
        return 2;
    }

    std::cout << "End main thread..." << std::endl;
    return 0;
}
