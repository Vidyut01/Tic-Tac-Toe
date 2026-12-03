#include "crow/crow_all.h"
#include "handler.h"

int main()
{
    crow::SimpleApp app;

    CROW_WEBSOCKET_ROUTE(app, "/ws")
    .onopen(OPEN_HANDLER)
    .onmessage(MESSAGE_HANDLER)
    .onclose(CLOSE_HANDLER);

    app.port(18080).run();
}
