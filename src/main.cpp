#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.UI.Notifications.h>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Data::Xml::Dom;
using namespace Windows::UI::Notifications;

int main(int argc, char* argv[])
{
    init_apartment(apartment_type::single_threaded);

    if (argc < 2)
    {
        std::wcerr << L"Usage: WinToastEXEC <path-to-xml>" << std::endl;
        return 1;
    }

    std::string xmlFilePath = argv[1];
    std::ifstream file(xmlFilePath);
    if (!file)
    {
        std::wcerr << L"Error: Could not open file: " << xmlFilePath.c_str() << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string xmlContent = buffer.str();

    // Convert to wstring for WinRT
    std::wstring wXmlContent(xmlContent.begin(), xmlContent.end());

    try
    {
        XmlDocument doc;
        doc.LoadXml(wXmlContent);

        hstring appId = L"Microsoft.Windows.Explorer";

        ToastNotification toast(doc);

        // Synchronization to keep process alive until user interacts
        std::mutex mtx;
        std::condition_variable cv;
        bool done = false;

        auto signalDone = [&]() {
            std::lock_guard<std::mutex> lock(mtx);
            done = true;
            cv.notify_one();
        };

        toast.Activated([&](ToastNotification const& sender, IInspectable const& args) {
            if (auto toastArgs = args.try_as<ToastActivatedEventArgs>())
            {
                std::wstring arguments = toastArgs.Arguments().c_str();
                std::wcout << L"User ACTIVATED toast. Arguments: " << arguments << std::endl;

                if (arguments.find(L"exec:") == 0)
                {
                    std::wstring cmdW = arguments.substr(5);
                    std::string cmd(cmdW.begin(), cmdW.end());
                    std::cout << "Executing command: " << cmd << std::endl;
                    system(cmd.c_str());
                }
            }
            else
            {
                 std::wcout << L"User ACTIVATED toast (no args)" << std::endl;
            }
            signalDone();
        });

        toast.Dismissed([&](ToastNotification const& sender, ToastDismissedEventArgs const& args) {
            std::wcout << L"User DISMISSED toast. Reason: " << static_cast<int>(args.Reason()) << std::endl;
            signalDone();
        });

        toast.Failed([&](ToastNotification const& sender, ToastFailedEventArgs const& args) {
             std::wcout << L"Toast FAILED. Error code: " << args.ErrorCode().value << std::endl;
             signalDone();
        });

        ToastNotificationManager::CreateToastNotifier(appId).Show(toast);
        
        std::wcout << L"Toast sent. Waiting for interaction..." << std::endl;
        
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&] { return done; });
        
        // Brief sleep to ensure stdout flushes and system calls return if extremely fast
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    catch (const hresult_error& ex)
    {
        std::wcerr << L"Error: " << ex.message().c_str() << std::endl;
        return 1;
    }
    catch (const std::exception& ex)
    {
         std::wcerr << L"Standard Exception: " << ex.what() << std::endl;
         return 1;
    }

    return 0;
}
