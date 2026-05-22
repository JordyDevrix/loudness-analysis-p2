#ifndef LOUDNESS_ANALYSIS_ANALYSISCONTROLLER_H
#define LOUDNESS_ANALYSIS_ANALYSISCONTROLLER_H

#include "../dependencies/httplib.h"

class AnalysisController {
    public: static void setupRoutes(httplib::Server &svr);
};

#endif //LOUDNESS_ANALYSIS_ANALYSISCONTROLLER_H
