# Beheerdocumentatie - CI/CD Pipelines en Kubernetes Deployment

Dit document beschrijft de pipelines voor continue integratie en continue deployment (CI/CD) via GitLab en de manier waarop de applicatie wordt gedeployed op een Kubernetes-cluster (zoals K3s).

## GitLab CI/CD Pipelines

De complete build-, test-, release- en deployment-flow is gedefinieerd in [.gitlab-ci.yml](../.gitlab-ci.yml) en maakt gebruik van modulaire pipeline-bestanden in de directory `ci/`.

De pipeline bestaat uit de volgende 5 opeenvolgende stages:

### 1. Test Stage
- **Bestand**: [ci/security.yml](../ci/security.yml)
- **Job**: `trivy_fs_scan`
- **Werking**: Voert een filesystem-scan uit op de broncode met behulp van Aquasec Trivy. De job faalt als er kwetsbaarheden met een ernstniveau van `HIGH` of `CRITICAL` worden gevonden.
- **Trigger**: Wordt alleen uitgevoerd bij Merge Requests.

### 2. Build Stage
- **Bestand**: [ci/build.yml](../ci/build.yml)
- **Jobs**:
  - `build`: Bouwt de productie Docker image en pusht deze naar de GitLab Container Registry (met de commit-SHA en als `latest`). Wordt uitgevoerd op de branches `main` en `dev`.
  - `build:test`: Bouwt een tijdelijke Docker image (getagd als `mr-latest`) voor integratietests. Wordt uitgevoerd op Merge Requests.
- **Docker Hub**: Logt ook in op Docker Hub om eventuele rate limits voor basis-images te voorkomen.

### 3. Fuzz Stage
- **Bestand**: [ci/fuzzing.yml](../ci/fuzzing.yml)
- **Job**: `apifuzzer_fuzz`
- **Werking**: Voert API fuzzing uit op basis van de OpenAPI-specificatie `api/openapi.yaml`. Start een RabbitMQ-service en de opgebouwde C++ docker container op als achtergrondservices. Het script wacht tot RabbitMQ beschikbaar is, maakt de vereiste queue `handyjam.loudness.tasks` aan en voert daarna de GitLab API Fuzzer uit tegen het adres van de C++ applicatie.
- **Trigger**: Wordt uitgevoerd bij Merge Requests.

### 4. Release Stage
- **Bestand**: [ci/release.yml](../ci/release.yml)
- **Job**: `release`
- **Werking**: Maakt gebruik van `semantic-release` om automatisch versienummers te bepalen, changelogs te genereren en Git-tags aan te maken op GitLab.
- **Trigger**: Wordt alleen uitgevoerd op commits naar de `main` branch.

### 5. Deploy Stage
- **Bestanden**: [ci/deploy.yml](../ci/deploy.yml) (Productie) en [ci/deploy-dev.yml](../ci/deploy-dev.yml) (Development)
- **Jobs**:
  - `deploy`: Deploys de code naar de Kubernetes namespace `handyjam`. Wordt getriggerd op de branch `main` en maakt gebruik van de manifesten in de map [k3s/](../k3s).
  - `deploy:dev`: Deploys de code naar de Kubernetes namespace `handyjam-dev`. Wordt getriggerd op de branch `dev` en maakt gebruik van de manifesten en patches in de map [k3s-dev/](../k3s-dev).
- **Werking**: Haalt de kubeconfig op, stelt de juiste image-tag in via Kustomize en voert een `kubectl apply -k` uit.

---

## Vereiste Omgevingsvariabelen in GitLab CI/CD

Om de pipelines succesvol te laten draaien, moeten de volgende variabelen worden ingesteld onder de GitLab projectinstellingen (**Settings -> CI/CD -> Variables**):

| Variabele Naam | Type | Omschrijving | Voorbeeldwaarde |
| :--- | :--- | :--- | :--- |
| `DOCKERHUB_USER` | Variable | De gebruikersnaam voor Docker Hub authenticatie. | `mijn-docker-gebruiker` |
| `DOCKERHUB_TOKEN` | Variable (Masked) | Een Personal Access Token van Docker Hub. | `dckr_pat_...` |
| `GITLAB_RELEASE_TOKEN` | Variable (Masked) | Een GitLab Access Token (zie hieronder) met schrijfrechten, gebruikt door semantic-release. | `glpat-OpgeslagenToken...` |
| `KUBE_CONFIG` | File / Variable | De base64-gecodeerde inhoud van het `kubeconfig`-bestand voor clusterauthenticatie. | `YXBpVmVyc2lvbjogdj...` |

---

## GitLab Access Tokens (GITLAB_RELEASE_TOKEN)

De release-job gebruikt `semantic-release` om wijzigingen terug te pushen naar de Git repository (voor tags en eventuele changelog updates). Hiervoor is een GitLab Access Token vereist.

### Aanmaken van het Token

1. Ga in de GitLab-omgeving naar het project.
2. Navigeer in het linkermenu naar **Settings -> Access Tokens**.
3. Klik op **Add new token**.
4. Vul een naam in (bijvoorbeeld `Loudness-Analysis-Release-Token`).
5. Selecteer de volgende scopes (rechten):
   - `api`: Voor het aanmaken van GitLab Releases en het uploaden van artifacts.
   - `write_repository`: Om commits en tags naar het project te kunnen pushen.
6. Selecteer de rol **Maintainer** (dit is vereist omdat de branch `main` vaak een protected branch is en ontwikkelaars of lagere rollen daar niet rechtstreeks naartoe mogen pushen).
7. Klik op **Create project access token**.
8. Kopieer het gegenereerde token direct en sla het op als de CI/CD variabele `GITLAB_RELEASE_TOKEN`.

---

## Kubernetes (K3s) Deployment en Configuratie

De Kubernetes manifesten bevinden zich in de mappen `k3s/` en `k3s-dev/`. De deployment maakt gebruik van **Kustomize** om configuratiebestanden te patchen op basis van de doelomgeving.

- **Productie**: Maakt direct gebruik van [k3s/deployment.yaml](../k3s/deployment.yaml), [k3s/service.yaml](../k3s/service.yaml) en [k3s/configmap.yaml](../k3s/configmap.yaml).
- **Development**: Gebruikt [k3s-dev/kustomization.yaml](../k3s-dev/kustomization.yaml) om de configuratie te deployen naar de namespace `handyjam-dev` en past een patch toe ([k3s-dev/configmap-patch.yaml](../k3s-dev/configmap-patch.yaml)) om de log-level op `DEBUG` in te stellen.

### ConfigMap Sleutels (`loudness-analysis-config`)

De ConfigMap definieert configuratie-omgevingsvariabelen voor de container:

- `LOG_LEVEL`: Bepaalt de log-granulariteit van de C++ applicatie (bijvoorbeeld `INFO` of `DEBUG`).
- `CPP_ENDPOINT`: Het interne HTTP-endpoint van de C++ server, gebruikt door de Python sidecar om taken door te sturen. Standaardwaarde: `http://localhost:8080/api/v1/analysis/file`.

### Secrets Beheer

De omgevingsvariabelen `RABBITMQ_URL` en `OPENROUTER_API_KEY` worden ingeladen vanuit Kubernetes Secrets:

```yaml
- name: RABBITMQ_URL
  valueFrom:
    secretKeyRef:
      key: RABBITMQ_URL
      name: rabbitmq
- name: OPENROUTER_API_KEY
  valueFrom:
    secretKeyRef:
      key: OPENROUTER_API_KEY
      name: openrouter-secrets
```

Dit betekent dat er vóór de deployment secrets aanwezig moeten zijn in de doelnamespace (`handyjam` of `handyjam-dev`), met daarin de bijbehorende sleutels. Deze geheimen kunnen handmatig worden aangemaakt met:

```bash
kubectl create secret generic rabbitmq \
  --from-literal=RABBITMQ_URL="amqp://gebruiker:wachtwoord@rabbitmq-service:5672/" \
  -n <namespace>

kubectl create secret generic openrouter-secrets \
  --from-literal=OPENROUTER_API_KEY="sk-or-v1-..." \
  -n <namespace>
```

#### Image Pull Secret (hsleiden-loudness-analysis)

Om ervoor te zorgen dat de Kubernetes-pods op de k3s cluster de Docker images uit de private GitLab Container Registry kunnen pullen, is een registry-inloggeheim vereist in Kubernetes. In de deploymentconfiguratie ([deployment.yaml](../k3s/deployment.yaml)) is dit geheim gedefinieerd onder `imagePullSecrets`:

```yaml
      imagePullSecrets:
        - name: hsleiden-loudness-analysis
```

Dit geheim moet handmatig in de k3s-cluster (via Rancher of direct via `kubectl`) worden aangemaakt in de doelnamespaces (`handyjam` en `handyjam-dev`).

##### Stappen om het token en het geheim aan te maken:

1. **Deploy Token aanmaken in GitLab**:
   - Ga in de GitLab-omgeving naar het project.
   - Navigeer in het linkermenu naar **Settings -> Repository**.
   - Vouw de sectie **Deploy tokens** uit en klik op **Add deploy token**.
   - Vul een naam in (bijvoorbeeld `k3s-registry-pull`).
   - Selecteer de scope `read_registry` (dit geeft leesrechten op de Container Registry).
   - Klik op **Create deploy token** en kopieer de gegenereerde gebruikersnaam en het token-wachtwoord.

2. **Secret aanmaken in Kubernetes**:
   - Voer het volgende commando uit om het Docker-registry secret aan te maken in de gewenste namespace:
     ```bash
     kubectl create secret docker-registry hsleiden-loudness-analysis \
       --docker-server=registry.gitlab.inf-hsleiden.nl \
       --docker-username="<deploy-token-gebruikersnaam>" \
       --docker-password="<deploy-token-wachtwoord>" \
       -n <namespace>
     ```
   - *Rancher Alternatief*: U kunt dit secret ook visueel aanmaken in de Rancher UI onder **Storage -> Secrets -> Registry Credentials** in de specifieke namespace. Vul hier `hsleiden-loudness-analysis` in als naam, `registry.gitlab.inf-hsleiden.nl` als adres, en de zojuist gegenereerde inloggegevens.

### Opslag en Volumes in Kubernetes

De C++ applicatie moet fysieke toegang hebben tot de audiobestanden om ze te kunnen analyseren via FFmpeg. De pod-definitie bevat de volgende volume-mounts:

1. **Temporary volume (`tmp`)**:
   - Gekoppeld aan `/tmp` via een `emptyDir` volume. Dit wordt gebruikt voor tijdelijke systeembewerkingen binnen de container.
2. **Library volume (`indexing-library`)**:
   - Gekoppeld aan `/music` in de container in read-only modus (`readOnly: true`).
   - Dit volume verwijst naar een `hostPath` op het Kubernetes-knooppunt: `/data/library`.
   - **Beheerdersactie**: Het Kubernetes-knooppunt (de host waarop de pod draait) moet de audiobibliotheek beschikbaar hebben op het pad `/data/library`. Zorg ervoor dat dit pad op de host de juiste leesrechten heeft en up-to-date bestanden bevat.

### Belangrijke opmerking over Prometheus Scraping

In de metadata van de pod-template ([deployment.yaml](../k3s/deployment.yaml)) is de scrape path gedefinieerd als:

```yaml
annotations:
  prometheus.io/scrape: "true"
  prometheus.io/path: "/actuator/prometheus"
  prometheus.io/port: "8080"
```

Aangezien de C++ applicatie in [main.cpp](../src/main/main.cpp) is geconfigureerd met de servlet-context `/api`, bevindt het prometheus-endpoint zich feitelijk op `/api/actuator/prometheus` (en `/api/metrics`). Beheerders moeten controleren of de scraping-engine (zoals Prometheus Operator) correct met dit servlet context pad overweg kan.
