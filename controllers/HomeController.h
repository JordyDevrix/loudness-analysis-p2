#ifndef HOME_CONTROLLER_H
#define HOME_CONTROLLER_H

#include "../dependencies/httplib.h"

class HomeController {
    public: static void setupRoutes(httplib::Server &svr);
};

#endif
