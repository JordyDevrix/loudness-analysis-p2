# Beheerdocumentatie - Loudness Analysis

Welkom bij de beheerdocumentatie voor het Loudness Analysis project. Dit document dient als startpunt en handleiding voor systeembeheerders, DevOps-engineers en ontwikkelaars die verantwoordelijk zijn voor het onderhoud, de configuratie, CI/CD-pipelines en de deployment van deze service.

## Inleiding

De Loudness Analysis service is ontworpen om de geluidssterkte (loudness), BPM (Beats Per Minute) en mood van audiobestanden te analyseren. De core van de applicatie is geschreven in C++23 en maakt gebruik van het SproutBoot framework om een HTTP REST API aan te bieden. Om taken synchroon te verwerken via een berichtenwachtrij (message queue), is er een Python sidecar-component toegevoegd die luistert naar taken in RabbitMQ en deze doorstuurt naar de C++ REST API.

Deze documentatie is opgesplitst in specifieke onderwerpen om de leesbaarheid en het onderhoud te vergemakkelijken.

## Inhoudsopgave

Gebruik de onderstaande links om naar de verschillende onderdelen van de beheerdocumentatie te navigeren:

- [Setup en Lokale Ontwikkeling](./setup.md)
  - Systeemvereisten en afhankelijkheden
  - Lokale installatie en compilatie
  - Draaien met Docker en Docker Compose
  - Volume-mounts en directory-indelingen
- [Systeemarchitectuur](./architecture.md)
  - Overzicht van de componenten (C++ en Python sidecar)
  - C++ API Server en endpoints
  - Python RabbitMQ Sidecar-werking
  - FFmpeg-integratie en Linux-specifieke details
  - Observability en Grafana-metrics
- [CI/CD Pipelines en Kubernetes Deployment](./ci_cd_deployment.md)
  - Structuur van de GitLab CI/CD-pipelines
  - Vereiste omgevingsvariabelen in GitLab CI/CD
  - Beheer van GitLab Access Tokens
  - Kubernetes-deployment en Kustomize-configuratie
  - Opslag en volumes in Kubernetes
- [Tech Stack](./tech_stack.md)
  - Overzicht van programmeertalen en runtimes
  - C++ bibliotheken en frameworks
  - Python sidecar-afhankelijkheden
  - Build-, test- en infrastructurele componenten
  - CI/CD- en DevOps-gerelateerde tools en versies


## Belangrijke Projectbestanden

Hieronder vindt u een overzicht van de belangrijkste bestanden in het project met links naar de broncode:

- [docker-compose.yml](../docker-compose.yml) - Definitie voor de lokale multi-container setup met RabbitMQ en de applicatie.
- [Dockerfile](../Dockerfile) - Multi-stage Docker-bouwinstructies voor de C++ compiler en de uiteindelijke runtime-omgeving.
- [.gitlab-ci.yml](../.gitlab-ci.yml) - Hoofdbestand van de GitLab CI/CD-pipeline.
- [python-rabbitmq/sidecar.py](../python-rabbitmq/sidecar.py) - Python script dat de brug vormt tussen de RabbitMQ-wachtrijen en de C++ HTTP REST API.
- [src/main/main.cpp](../src/main/main.cpp) - Het startpunt van de C++ applicatie.
- [CMakeLists.txt](../CMakeLists.txt) - CMake-bouwconfiguratie voor de C++-code.
- [vcpkg.json](../vcpkg.json) - C++ bibliotheekafhankelijkheden.
