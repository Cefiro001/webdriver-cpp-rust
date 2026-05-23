# Clients WebDriver pour C++ et Rust

Langues: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | Français | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

Ce dépôt contient de petits clients WebDriver, avec peu de dépendances, pour C++ et Rust.

Les deux clients communiquent directement avec l'API HTTP W3C WebDriver, peuvent démarrer automatiquement le processus du pilote et utilisent Firefox par défaut, tout en exposant la prise en charge de Chrome et Edge dans l'API.

## Structure

- `cpp/`: bibliothèque WebDriver pour C++23
- `rust/`: bibliothèque WebDriver pour Rust 2024 edition

## Fonctionnalités

- Démarrage automatique de `geckodriver`, `chromedriver` ou `msedgedriver`
- Prise en charge de Firefox, Chrome et Edge
- Recherche d'éléments, accès au texte et aux attributs, clic, effacement, envoi de touches, attentes implicites et exécution JavaScript retournant des tableaux de chaînes
- Fonctionne sous Windows et Linux
- Vérifications de taille et traitement borné des réponses HTTP
- Journalisation de débogage pour le service WebDriver et le trafic HTTP

## Recherche du pilote

Les exécutables de pilote sont recherchés dans cet ordre:

1. Chemin explicite dans la configuration
2. Variables d'environnement
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Répertoire de travail courant
4. `./drivers`
5. `PATH`

Sous Windows, les noms d'exécutables utilisent `.exe`. Sous Linux, ils n'ont pas d'extension.

## Compilation

C++:

```powershell
cd cpp
cmake -S . -B build -A x64
cmake --build build --config Release
```

Rust:

```powershell
cd rust
cargo build --release --examples
```

Consultez le README de chaque sous-répertoire pour plus de détails.

- [README C++](cpp/README.fr.md)
- [README Rust](rust/README.fr.md)
