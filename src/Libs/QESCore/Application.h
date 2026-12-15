#ifndef APPLICATION_H
#define APPLICATION_H
#include "QESCore_global.h"
#include <QtWidgets/QApplication>
namespace QES {

class QESCORE_EXPORT Application : public QApplication
{
public:

    Application(int argc, char **argv);
    ~Application();
    int exec();

private:
    void initApplication(int argc, char **argv);
    void loadPlugins();

private:
    class EventBusManager* m_busMager;
    class PluginManager* m_plgMager;

};
}
#endif // APPLICATION_H
