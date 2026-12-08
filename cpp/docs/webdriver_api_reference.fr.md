# Référence de l'API cppwebdriver

Langues: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | Français | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

En-tête:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

Espace de noms:

```cpp
namespace cppwebdriver
```

Ce document liste l'API publique disponible après inclusion de `webdriver.hpp`.

## Démarrage rapide

```cpp
#include "cppwebdriver/webdriver.hpp"

#include <iostream>

int main()
{
    cppwebdriver::WebDriver driver = cppwebdriver::WebDriver::firefox(true);
    driver.get("https://example.com/");

    auto heading = driver.find_element(cppwebdriver::By::css_selector("h1"));
    std::cout << driver.title() << "\n";
    std::cout << heading.text() << "\n";

    driver.quit();
}
```

## enum Browser

Type de navigateur utilisé pour la session WebDriver.

| Valeur | Description |
| --- | --- |
| `Firefox` | Utilise Firefox avec geckodriver. |
| `Chrome` | Utilise Google Chrome avec chromedriver. |
| `Edge` | Utilise Microsoft Edge avec msedgedriver. |

## enum LocatorStrategy

Stratégie de recherche d'éléments: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. En général, utilisez plutôt les fonctions de fabrique de `By`.

## Fonctions de conversion du navigateur

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

- `to_string` retourne le nom utilisé dans les capabilities WebDriver.
- `browser_from_string` accepte `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge` et `microsoftedge`.
- Les noms non pris en charge déclenchent `std::invalid_argument`.

## struct By

```cpp
struct By {
    LocatorStrategy strategy;
    std::string value;

    static By id(std::string value);
    static By name(std::string value);
    static By css_selector(std::string value);
    static By xpath(std::string value);
    static By link_text(std::string value);
    static By partial_link_text(std::string value);
    static By tag_name(std::string value);
};
```

Condition de recherche passée à `find_element` et `find_elements`.

| Fonction | Description |
| --- | --- |
| `By::id(value)` | Recherche par attribut HTML `id`. |
| `By::name(value)` | Recherche par attribut HTML `name`. |
| `By::css_selector(value)` | Recherche par sélecteur CSS. |
| `By::xpath(value)` | Recherche par XPath. |
| `By::link_text(value)` | Recherche un lien par texte exact. |
| `By::partial_link_text(value)` | Recherche un lien par texte partiel. |
| `By::tag_name(value)` | Recherche par nom de balise HTML. |

## struct BrowserOptions

| Champ | Défaut | Description |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | Navigateur à lancer. |
| `headless` | `true` | Lance le navigateur sans fenêtre visible. |
| `browser_binary` | vide | Chemin explicite vers l'exécutable du navigateur. |
| `arguments` | vide | Arguments de lancement supplémentaires. |

## struct ServiceOptions

| Champ | Défaut | Description |
| --- | --- | --- |
| `auto_start` | `true` | Démarre automatiquement le service WebDriver. |
| `driver_executable` | vide | Chemin explicite vers l'exécutable du pilote. |
| `port` | `0` | Choisit automatiquement un port libre si la valeur est `0`. |
| `log_path` | vide | Destination des journaux stdout/stderr du service. |
| `arguments` | vide | Arguments supplémentaires transmis au service. |
| `startup_timeout` | `15 secondes` | Temps maximal d'attente du démarrage. |

Si `auto_start` vaut `false`, définissez `port` sur le port d'un service WebDriver déjà lancé.

## struct DebugOptions

| Champ | Défaut | Description |
| --- | --- | --- |
| `enabled` | `false` | Active les journaux de débogage. |
| `dump_http` | `false` | Journalise uniquement la méthode HTTP, le statut et la taille des corps de message. |
| `keep_driver_alive` | `false` | N'arrête pas de force le processus du pilote à la fermeture. |
| `log_path` | vide | Chemin du journal HTTP. Utilise `webdriver-http.log` si vide. |

## struct WebDriverConfig

Configuration principale contenant `browser`, `service`, `debug` et `http_timeout`.

## class WebDriverError

Exception levée lorsque l'API HTTP WebDriver renvoie une erreur ou qu'une requête échoue.

| Membre | Description |
| --- | --- |
| `http_status()` | Code d'état HTTP. |
| `method()` | Méthode HTTP en échec. |
| `path()` | Chemin de l'API WebDriver en échec. |
| `response_body()` | Corps brut de la réponse du service WebDriver. |

## class WebElement

Représente un élément DOM retourné par `find_element` ou `find_elements`.

| Membre | Description |
| --- | --- |
| `id()` | Retourne l'identifiant interne WebDriver de l'élément. |
| `text()` | Retourne le texte visible en UTF-8. |
| `attribute(name)` | Retourne une valeur d'attribut. |
| `click()` | Clique sur l'élément. |
| `clear()` | Efface un élément de saisie. |
| `send_keys(text)` | Envoie du texte UTF-8 à un élément de saisie. |

Les opérations sur un `WebElement` vide construit par défaut lèvent `std::logic_error`.

## class WebDriver

Gère une session de navigateur. `WebDriver` est déplaçable mais non copiable.

| Membre | Description |
| --- | --- |
| `WebDriver(config)` | Démarre le service configuré et crée une session. |
| `firefox(headless)` | Crée une session Firefox. |
| `chrome(headless)` | Crée une session Chrome. |
| `edge(headless)` | Crée une session Edge. |
| `get(url)` | Navigue vers une URL. |
| `current_url()` | Retourne l'URL courante. |
| `title()` | Retourne le titre de la page. |
| `find_element(by)` | Retourne le premier élément correspondant. |
| `find_elements(by)` | Retourne tous les éléments correspondants. |
| `execute_script_strings(script)` | Exécute JavaScript et convertit un résultat `string[]` en `std::vector<std::string>`. |
| `set_implicit_wait(timeout)` | Définit l'attente implicite. |
| `quit()` | Termine la session. Peut être appelé plusieurs fois. |
| `active()` | Indique si la session est active. |

## Recherche du pilote

Ordre de recherche : `ServiceOptions::driver_executable`, variables d’environnement, puis répertoires de `PATH` désignés par un chemin absolu.

Variables: Firefox utilise `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`, Chrome utilise `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`, Edge utilise `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
