#include "app.h"
#include "port.h"

int main(void)
{
    static app_t app;
    static in_t in;
    out_t out;

    app_init(&app, port_boot());
    port_start();
    for (;;) {
        port_wait_tick();
        port_read(&in);
        app_step(&app, &in, &out);
        port_write(&out);
        port_checkin();
        if (out.sleep) port_sleep();
    }
}
