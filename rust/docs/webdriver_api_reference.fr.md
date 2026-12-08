# Référence de l'API rswebdriver

Langues: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | Français | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

Ce document liste l'API publique du crate Rust `rswebdriver`.

## Démarrage rapide

```rust
use rswebdriver::{By, WebDriver};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let driver = WebDriver::firefox(true)?;
    driver.get("https://example.com/")?;

    let heading = driver.find_element(By::css_selector("h1"))?;
    println!("{}", driver.title()?);
    println!("{}", heading.text()?);

    driver.quit()?;
    Ok(())
}
```

## Alias Result

`pub type Result<T> = std::result::Result<T, WebDriverError>;`

## enum Browser

Type de navigateur: `Firefox`, `Chrome`, `Edge`.

| Membre | Description |
| --- | --- |
| `as_webdriver_name()` | Retourne `firefox`, `chrome` ou `MicrosoftEdge`. |
| `driver_file_name()` | Retourne le nom d'exécutable du pilote pour la plateforme. |
| `FromStr` | Accepte `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`. |
| `Display` | Écrit le nom de capability WebDriver. |

## enum LocatorStrategy

Stratégie de recherche d'éléments: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. En général, utilisez plutôt les fonctions de fabrique de `By`.

## struct By

`By` contient les champs publics `strategy: LocatorStrategy` et `value: String`. Il est passé à `find_element` et `find_elements`.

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
| `browser_binary` | `None` | Chemin explicite vers l'exécutable du navigateur. |
| `arguments` | vide | Arguments de lancement supplémentaires. |

## struct ServiceOptions

| Champ | Défaut | Description |
| --- | --- | --- |
| `auto_start` | `true` | Démarre automatiquement le service WebDriver. |
| `driver_executable` | `None` | Chemin explicite vers l'exécutable du pilote. |
| `port` | `None` | Choisit un port libre au démarrage automatique. Obligatoire si `auto_start` vaut `false`. |
| `log_path` | `None` | Destination des journaux stdout/stderr du service. |
| `arguments` | vide | Arguments supplémentaires transmis au service. |
| `startup_timeout` | `15 secondes` | Temps maximal d'attente du démarrage. |

## struct DebugOptions

| Champ | Défaut | Description |
| --- | --- | --- |
| `enabled` | `false` | Active les journaux de débogage. |
| `dump_http` | `false` | Journalise uniquement la méthode HTTP, le statut et la taille des corps de message. |
| `keep_driver_alive` | `false` | N'arrête pas de force le processus du pilote à la fermeture. |
| `log_path` | `None` | Chemin du journal HTTP. Utilise `webdriver-http.log` si vide. |

## struct WebDriverConfig

Configuration principale contenant `browser`, `service`, `debug` et `http_timeout`.

## struct WebDriverError

Type d'erreur du crate.

| Membre | Description |
| --- | --- |
| `new(message)` | Crée une erreur générale. |
| `protocol(message, status, method, path, body)` | Crée une erreur avec les détails HTTP WebDriver. |
| `http_status()` | Retourne le code d'état HTTP optionnel. |
| `method()` | Retourne la méthode HTTP optionnelle. |
| `path()` | Retourne le chemin d'API WebDriver optionnel. |
| `response_body()` | Retourne le corps brut optionnel de la réponse. |

## struct WebElement

Représente un élément DOM retourné par `find_element` ou `find_elements`.

| Membre | Description |
| --- | --- |
| `id()` | Retourne l'identifiant interne WebDriver de l'élément. |
| `text()` | Retourne le texte visible en UTF-8. |
| `attribute(name)` | Retourne une valeur d'attribut. |
| `click()` | Clique sur l'élément. |
| `clear()` | Efface un élément de saisie. |
| `send_keys(text)` | Envoie du texte UTF-8 à un élément de saisie. |

## struct WebDriver

Gère une session de navigateur. `WebDriver` est clonable; les clones partagent la même session.

| Membre | Description |
| --- | --- |
| `new(config)` | Démarre le service configuré et crée une session. |
| `firefox(headless)` | Crée une session Firefox. |
| `chrome(headless)` | Crée une session Chrome. |
| `edge(headless)` | Crée une session Edge. |
| `get(url)` | Navigue vers une URL. |
| `current_url()` | Retourne l'URL courante. |
| `title()` | Retourne le titre de la page. |
| `find_element(by)` | Retourne le premier élément correspondant. |
| `find_elements(by)` | Retourne tous les éléments correspondants. |
| `execute_script_strings(script)` | Exécute JavaScript et convertit un résultat `string[]` en `Vec<String>`. |
| `set_implicit_wait(timeout)` | Définit l'attente implicite. |
| `quit()` | Termine la session. |
| `active()` | Indique si la session est active. |

## Recherche du pilote

Ordre de recherche : `ServiceOptions::driver_executable`, variables d’environnement, puis répertoires de `PATH` désignés par un chemin absolu.

Variables: Firefox utilise `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`, Chrome utilise `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`, Edge utilise `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
