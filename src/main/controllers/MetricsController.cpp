#include "../dependencies/spring.h"
#include "../dependencies/MetricsRegistry.h"

using namespace SproutBoot;

class MetricsController : public RestController
{
public:
    MetricsController() : RestController("")
    {
        getMapping("/metrics", metricsEndpoint);
        getMapping("/actuator/prometheus", metricsEndpoint);
    }

    static std::string metricsEndpoint()
    {
        return MetricsRegistry::getInstance().toPrometheusFormat();
    }
};

static MetricsController metricsController;
