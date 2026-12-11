#ifndef LOGLISTENER_H
#define LOGLISTENER_H

#include <AppWindowListener.h>
class LogListener : public QES::ui::AppWindowListener
{
public:
    LogListener();

    // AppWindowListener interface
public:
    void onWindowReady(QES::ui::AppWindow &shell) Q_DECL_OVERRIDE;
};

#endif // LOGLISTENER_H
