# Serre intelligente — STM32G031K8

![Maquette de la serre : carte Nucleo, écran LCD, pompe, ventilateur et capteurs](docs/images/montage.jpg)

Mini-serre automatique pilotée par un microcontrôleur STM32 et programmée en C avec la bibliothèque HAL de ST.
Elle mesure la température, l'humidité du sol et la luminosité, puis commande une pompe, un ventilateur et un éclairage.
Elle se règle avec quatre boutons et un écran LCD, fonctionne sans PC et peut être supervisée depuis Node-RED.

Projet du module Microcontrôleur (CESI, 4e année), réalisé en binôme par **Lucas Olivet** et un camarade de promotion.

## Points techniques

- **Régulation automatique** avec hystérésis, et arrosage par cycles géré par une machine à états.
- **Boutons lus toutes les 1 ms** dans l'interruption SysTick : anti-rebond de 20 ms, appui court, appui long.
- **Commande des moteurs en PWM** (1 kHz), avec une rampe de démarrage pour limiter le pic de courant.
- **Réglages conservés en flash**, dans une page réservée par le script du linker, avec signature et somme de contrôle.
- **Watchdog matériel** : la carte redémarre seule si le programme se bloque.
- **Pilote d'écran HD44780** écrit pour le projet, en mode 4 bits, avec resynchronisation automatique.
- **Liaison série** : mesures envoyées en JSON, commandes reçues par interruption.

## Architecture

```mermaid
flowchart LR
    T["Température<br/>TMP235"] -->|ADC| N
    H["Humidité du sol<br/>capteur capacitif"] -->|ADC| N
    L["Luminosité"] -->|ADC| N
    B["4 boutons"] -->|GPIO| N
    N["Nucleo<br/>STM32G031K8<br/>éclairage : LED LD3"]
    N -->|"GPIO, 4 bits"| E["Écran LCD 2x16"]
    N -->|"PWM 1 kHz"| M["MotoDriver2<br/>pont en H L298N"]
    M --> P["Pompe"]
    M --> V["Ventilateur"]
    N <-->|"UART, JSON"| PC["PC, Node-RED<br/>(facultatif)"]
    A["4 piles AA"] -->|6 V| M
    M -->|5 V| N
```

### Arrosage en mode automatique

L'eau met du temps à atteindre le capteur : arroser sans s'arrêter jusqu'au seuil noierait la plante.
La pompe suit donc des cycles courts.

```mermaid
stateDiagram-v2
    state "Repos (pompe à 0 %)" as Repos
    state "Arrosage (pompe à 100 %)" as Arrosage
    state "Pause (pompe à 0 %)" as Pause
    [*] --> Repos
    Repos --> Arrosage : humidité sous le seuil
    Arrosage --> Pause : 3 s écoulées
    Pause --> Arrosage : 30 s écoulées
    Arrosage --> Repos : humidité au-dessus du seuil + 5 %
    Pause --> Repos : humidité au-dessus du seuil + 5 %
```

## Aperçu

| Accueil | Pilotage | Seuil d'humidité |
|---|---|---|
| ![Écran d'accueil](docs/images/ecran-accueil.jpg) | ![Écran de pilotage](docs/images/ecran-pilotage.jpg) | ![Écran du seuil d'humidité](docs/images/ecran-seuil-humidite.jpg) |
| **Étalonnage** | **Seuil de température** | **Seuil de luminosité** |
| ![Écran d'étalonnage](docs/images/ecran-etalonnage.jpg) | ![Écran du seuil de température](docs/images/ecran-seuil-temperature.jpg) | ![Écran du seuil de luminosité](docs/images/ecran-seuil-luminosite.jpg) |

Exemple d'affichage du tableau de bord Node-RED (flow à importer : [node-red/flow-serre.json](node-red/flow-serre.json),
port série à adapter à son PC) :

![Tableau de bord Node-RED](docs/images/tableau-de-bord-node-red.png)

## Problèmes rencontrés

| Problème | Cause | Solution |
|---|---|---|
| La pompe et le ventilateur se déclenchaient tout seuls | Les parasites des moteurs créaient de faux appuis, car les boutons étaient lus par interruption externe (EXTI) | Lecture toutes les 1 ms : un changement n'est validé qu'après 20 ms de lecture stable |
| L'écran affichait des caractères erronés | En mode 4 bits, un parasite suffit à décaler la communication quand un moteur démarre ou s'arrête | Resynchronisation 300 ms après chaque changement d'état d'un moteur, puis toutes les 0,5 s tant qu'il tourne |

Bugs corrigés dans la version `v1.1` :

- la pompe pouvait rester allumée en quittant le mode AUTO avec le bouton pendant un arrosage ;
- avec un seuil d'humidité de 95 % ou plus, l'arrosage ne s'arrêtait jamais : le seuil est maintenant limité à 94 % ;
- un étalonnage invalide fait en mode AUTO déclenchait l'arrosage : il n'est plus possible qu'en mode MANU ;
- la configuration Release ne réservait pas la page de flash des réglages.

## Matériel

| Élément | Référence |
|---|---|
| Microcontrôleur | [Carte Nucleo-32 STM32G031K8](https://www.st.com/en/evaluation-tools/nucleo-g031k8.html) |
| Capteur de température | [TMP235](https://www.ti.com/product/TMP235) (sortie analogique) |
| Capteur d'humidité du sol | [Seeed 101020614](https://wiki.seeedstudio.com/Grove-Capacitive_Moisture_Sensor-Corrosion-Resistant/) (capacitif) |
| Capteur de luminosité | Photorésistance |
| Écran | LCD 2x16, contrôleur HD44780, mode 4 bits |
| Pompe | Pas de référence exacte |
| Ventilateur | Sunon MF50100V1 |
| Commande des moteurs | [Carte MotoDriver2](https://joy-it.net/en/products/SBC-Motodriver2) (Joy-IT, pont en H L298N) |
| Éclairage | LED LD3 de la Nucleo |
| Interface | 4 boutons poussoirs (MODE, LED, VENTILATEUR, POMPE) |
| Alimentation | 4 piles AA de 1,5 V (6 V) |

## Câblage

| Élément | Broche STM32 | Broche Nucleo | Périphérique |
|---|---|---|---|
| Capteur de température | PA0 | A0 | ADC1, canal 0 |
| Capteur d'humidité | PA1 | A1 | ADC1, canal 1 |
| Capteur de luminosité | PA4 | A2 | ADC1, canal 4 |
| Bouton MODE (Bleu) | PB5 | D11 | Entrée, pull-up |
| Bouton LED (Vert) | PA15 | D2 | Entrée, pull-up |
| Bouton VENTILATEUR (Blanc) | PA7 | A7 | Entrée, pull-up |
| Bouton POMPE (Rouge) | PB4 | D12 | Entrée, pull-up |
| LCD RS / E | PB1 / PA10 | D3 / D4 | Sortie GPIO |
| LCD D4 / D5 / D6 / D7 | PA9 / PB2 / PB8 / PB9 | D5 / D7 / D8 / D10 | Sortie GPIO |
| Pompe | PA8 | D9 | PWM TIM1 canal 1 → MotoDriver2 Input 1 |
| Ventilateur | PB0 | D6 | PWM TIM3 canal 3 → MotoDriver2 Input 3 |
| LED | PC6 | LD3 (sur la carte) | PWM TIM3 canal 1 |
| Liaison série avec le PC | PA2 / PA3 | — | USART2, via le ST-Link (câble USB) |

- Les boutons sont reliés entre leur broche et **GND** (pull-up interne activée).
- Les capteurs sont alimentés en **3,3 V** pour ne pas dépasser la plage de l'ADC.
- Les PWM tournent à **1 kHz** (prescaler 15, période 999).
- La MotoDriver2 est alimentée par les 4 piles (6 V). Son **GND est commun avec celui de la Nucleo**.
  Les entrées Input 2 et Input 4 sont reliées à GND (les moteurs ne tournent que dans un sens).

Brochage généré par CubeMX : [Projet-serres/Projet-serres.pdf](Projet-serres/Projet-serres.pdf)

## Organisation du code

Le code écrit pour le projet se trouve dans `Projet-serres/Core/` (`Src/` pour les `.c`, `Inc/` pour les `.h`).

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée (généré par CubeMX) : initialise les périphériques, puis appelle `greenhouse_loop()` en boucle |
| `greenhouse.c/.h` | Logique de la serre : écrans, modes, seuils, étalonnage, régulation, commandes du PC |
| `lcd.c/.h` | Pilote de l'écran LCD HD44780 en mode 4 bits |
| `button.c/.h` | Lecture des boutons toutes les 1 ms (SysTick) : anti-rebond, appui court, appui long |
| `temperature.c/.h` | Lecture du TMP235, moyenne glissante, conversion en dixièmes de °C |
| `humidity.c/.h` | Lecture du capteur d'humidité, moyenne glissante, conversion en % selon l'étalonnage |
| `light.c/.h` | Lecture du capteur de luminosité, moyenne glissante, conversion en % |
| `motor.c/.h` | Commande de la pompe et du ventilateur en PWM, avec rampe de démarrage |
| `led.c/.h` | Commande de l'éclairage en PWM (0 à 100 %) |
| `serial.c/.h` | Liaison série avec le PC : envoi de texte, réception des commandes en interruption |
| `storage.c/.h` | Sauvegarde des réglages dans la dernière page de la mémoire flash |
| `gpio_utils.h` | Fonction utilitaire d'écriture sur une broche |

- `Projet-serres.ioc` : configuration des broches et des périphériques (CubeMX).
- `STM32G031K8TX_FLASH_serre.ld` : script du linker, qui réserve les 2 derniers Ko de flash à la sauvegarde.
- Les autres fichiers (`stm32g0xx_*`, `system_*`, `syscalls.c`, `sysmem.c`, `Startup/`, `Drivers/`)
  sont générés par CubeMX ou fournis par ST.

## Utilisation

### Première mise en service

1. Mettre la serre sous tension : elle démarre en mode MANU.
2. Étalonner le capteur d'humidité (voir plus bas).
3. Régler les trois seuils.
4. Sur l'écran Pilotage, appuyer longuement sur **MODE (Bouton bleu)** pour passer en AUTO.

### Les boutons

| Bouton | Appui court | Appui long (≥ 1 s) |
|---|---|---|
| **MODE (Bleu)** | Écran suivant | Écran Pilotage : bascule AUTO ↔ MANU |
| **LED (Vert)** | Écran précédent | Écran Pilotage, en MANU : allume / éteint la LED |
| **POMPE (Rouge)** | Pilotage (MANU) : pompe marche / arrêt · Seuils : **+** · Étalonnage : enregistre « sol mouillé » | Seuils, maintenu : fait défiler **+** |
| **VENTILATEUR (Blanc)** | Pilotage (MANU) : ventilateur marche / arrêt · Seuils : **−** · Étalonnage : enregistre « sol sec » | Seuils, maintenu : fait défiler **−** |

### Les écrans

| Écran | Affichage |
|---|---|
| Accueil | Température, humidité, luminosité, mode (AUTO / MANU) |
| Pilotage | Mode, état de la LED (L), de la pompe (P) et du ventilateur (V) |
| Seuil humidité | Seuil d'humidité du sol, en % (défaut : 40 %) |
| Étalonnage humidité | Mesure brute actuelle, références « sol sec » (S) et « sol mouillé » (H) |
| Seuil température | Seuil de température, en °C (défaut : 25,0 °C) |
| Seuil luminosité | Seuil de luminosité, en % (défaut : 60 %) |

### Étalonnage du capteur d'humidité

1. En mode MANU, aller sur l'écran **Étalonnage humidité**.
2. Planter le capteur dans de la **terre sèche**, attendre que la mesure se stabilise, appuyer sur **VENTILATEUR (Blanc)**.
3. **Arroser** la terre, attendre la stabilisation, appuyer sur **POMPE (Rouge)**.

L'étalonnage est valide quand la valeur « sec » est **supérieure** à la valeur « mouillé »
(la tension du capteur baisse quand l'humidité augmente).

### Mode manuel

La pompe, le ventilateur et la LED sont commandés en tout ou rien (0 % ou 100 %),
avec les boutons sur l'écran **Pilotage** ou depuis le PC.

### Mode automatique

Accessible uniquement si le capteur d'humidité est **étalonné**.

| Actionneur | Démarre quand… | Puissance | S'arrête quand… |
|---|---|---|---|
| Pompe | humidité < seuil | 100 %. Cycles de **3 s d'arrosage, puis 30 s de pause** pour laisser l'eau pénétrer | humidité > seuil + 5 % |
| Ventilateur | température > seuil | 100 % | température < seuil − 1,0 °C |
| LED | luminosité < seuil | Proportionnelle à l'écart (plus il fait sombre, plus elle éclaire) | luminosité > seuil + 5 % |

L'écart entre le démarrage et l'arrêt (**hystérésis**) évite que les actionneurs s'allument
et s'éteignent en permanence autour du seuil. Au démarrage, une **rampe** fait passer les moteurs de 40 % à 100 % en 0,3 s, pour limiter le pic de courant. L'arrêt est immédiat.

## Liaison série avec le PC

Facultative : la serre fonctionne sans PC. Réglages : **115200 bauds, 8 bits, sans parité, 1 bit de stop**.

```bash
ls /dev/tty.usbmodem*                 # trouver le port (macOS)
screen /dev/tty.usbmodemXXXX 115200   # quitter : Ctrl+A, puis K, puis Y
```

### Données envoyées

Une ligne JSON par seconde, lisible par exemple avec Node-RED :

```json
{"temp":235,"hum":42,"light":55,"pump":0,"fan":0,"led":8,"mode":"AUTO","temperature_threshold":250,"humidity_threshold":40,"light_threshold":60,"wet_calibration":1200,"dry_calibration":3000,"humidity_raw":2244,"watchdog_resets":0,"pump_runtime_s":12,"fan_runtime_s":340,"led_runtime_s":1250}
```

| Champ | Signification |
|---|---|
| `temp`, `temperature_threshold` | Température et son seuil, en **dixièmes de °C** (235 = 23,5 °C) |
| `hum`, `light`, `humidity_threshold`, `light_threshold` | Humidité, luminosité et leurs seuils, en % |
| `pump`, `fan`, `led` | Puissance des actionneurs, en % |
| `mode` | `AUTO` ou `MANU` |
| `dry_calibration`, `wet_calibration`, `humidity_raw` | Étalonnage et mesure brute du capteur d'humidité (0 à 4095) |
| `watchdog_resets` | Nombre de redémarrages provoqués par le watchdog |
| `pump_runtime_s`, `fan_runtime_s`, `led_runtime_s` | Temps de fonctionnement, en secondes |

### Commandes acceptées

Une lettre **majuscule**, suivie d'un nombre si besoin, puis Entrée. Elles fonctionnent quel que soit l'écran affiché.

| Commande | Effet | Modes |
|---|---|---|
| `A` | Passe en AUTO (ignorée si le capteur n'est pas étalonné) | Tous |
| `M` | Passe en MANU et arrête tous les actionneurs | Tous |
| `T250` | Seuil de température, en dixièmes de °C (1 à 1000) | Tous |
| `H40` | Seuil d'humidité, en % (1 à 94) | Tous |
| `L60` | Seuil de luminosité, en % (1 à 100) | Tous |
| `P1` / `P0` | Pompe marche / arrêt | MANU |
| `F1` / `F0` | Ventilateur marche / arrêt | MANU |
| `E1` / `E0` | Éclairage marche / arrêt | MANU |
| `D3000` | Étalonnage « sol sec » (0 à 4095) | MANU |
| `W1200` | Étalonnage « sol mouillé » (0 à 4095) | MANU |

Laisser environ 0,2 s entre deux commandes.

## Fiabilité

- **Sauvegarde en flash** : l'étalonnage, les seuils, les temps de fonctionnement et le compteur de watchdog
  sont conservés sans alimentation. Une somme de contrôle détecte les données abîmées.
  Les seuils réglés avec les boutons sont enregistrés en quittant l'écran.
  Les temps de fonctionnement sont enregistrés en même temps que les réglages.
- **Watchdog (IWDG)** : si le programme se bloque, la carte redémarre toute seule au bout d'environ 4 s.
- **Mesures filtrées** : moyenne glissante sur 32 mesures pour chaque capteur.
- **Écran auto-réparé** : il est resynchronisé toutes les 5 s, ou toutes les 0,5 s quand un moteur tourne, car les parasites peuvent le brouiller.

## Compiler et programmer la carte

1. Cloner le dépôt.
2. Dans STM32CubeIDE : *File → Import → Existing Projects into Workspace*, puis choisir le dossier `Projet-serres/`.
3. Compiler en configuration **Debug** (*Project → Build Project*), brancher la carte en USB, puis *Run*.

## Documentation du code

Générée avec Doxygen, à la racine du dépôt :

```bash
doxygen Doxyfile
open doc/html/index.html
```

Le dossier `doc/` est généré sur le PC et n'est pas versionné.
