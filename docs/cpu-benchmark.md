# CPU de Xenia sur MPC

L’optimisation porte sur le worker de synchronisation des paramètres. Il conserve son intervalle de 10 ms pour le programme courant et les notifications hôte. Il ne parcourt les paramètres que lorsqu’une action doit être relâchée, qu’une valeur doit être relue ou que le moteur signale une révision. Une relecture différée par une manipulation en cours signale à nouveau du travail. Les textes, le skin partagé et les notifications d’affichage conservent leurs cadences.

## Comparaison Release

La référence est `4b527f7` avec les changements locaux de mémoire DSP et de skin déjà présents au début de la campagne. Seul `src/XeniaPlugin.cpp` diffère dans le candidat. Les deux binaires sont ARM64, compilés avec Zig pour Cortex-A55, glibc 2.36 et MPC Plugin SDK 1.1 (`c2a720c`).

| ELF | SHA-256 |
|---|---|
| Référence | `e739282bc23c78f2bdee9a514e957ff33bcce80e145767cfbe84a35fec2fd6a8` |
| Candidat | `436c5106d6dbfb2feda40ab8e2fec006d0715cbd2713cdb01648e275ae60b8c5` |

| Cas | Vérification locale |
|---|---|
| BLD-02 | Réussi avec `tools/validate_sdk.py`. Zéro erreur et 508 avertissements de géométrie Q-Link déjà présents sur le même skin. Le validateur SDK générique signale aussi l’absence de `file32`. Xenia déclare uniquement ARM64. |
| PAR-02 / LIF-01, partiel | Hôte Windows avec moteur simulé. Huit répétitions de PRESET + sur deux instances sans callback audio, puis une répétition sur l’instance restante après fermeture de l’autre. |
| STA-02 / STA-03, partiel | Contrat VST, restauration d’un état ancien synthétique, sauvegarde MPCP, rejet d’un chunk tronqué et état après fermeture d’une autre instance. |
| PERF-01 | Quatre instances du moteur simulé sous Windows, callbacks arrêtés. Après 2 s de chauffe, deux mesures de 10 s par build en ordre alterné donnent 0,31 à 0,62 % d’un cœur pour chaque version. |

## Comparaison sur la One Gen 2

Le banc VST autonome a utilisé le firmware 3.10.1.12 et la ROM XT 2.33 déjà présente sur la MPC. Les binaires ont été chargés depuis un dossier temporaire. Le masque autorisé était 0–7. Les politiques de fréquence exposaient 1,8 GHz maximum pour les cœurs 0–3 et 2,4 GHz pour les cœurs 4–7.

La mesure commence après 2 s de chauffe, avec l’horloge DSP à 100 %. Le CPU est le temps CPU du processus du banc, tous threads compris, rapporté à la capacité d’un cœur. Le p99 et le maximum portent sur un appel `processReplacing` d’une instance. Avec des blocs de 128 trames, la période est de 2,90 ms à 44,1 kHz et de 2,67 ms à 48 kHz. Les décrochages proviennent du compteur du moteur, relevé au début et à la fin de chaque fenêtre. L’attaque est le premier échantillon de l’un des deux canaux dont l’amplitude dépasse 0,0001, mesuré depuis l’offset MIDI du milieu de bloc.

| Charge | CPU référence → candidat | P99 / max référence → candidat | Décrochages |
|---|---:|---:|---:|
| 2 instances en pause, 2 × 8 s par build | 1,805 / 1,796 % → 1,452 / 1,440 % | Callbacks arrêtés | 0 dans les deux builds |
| 1 instance, callbacks sans MIDI, 5 s à 44,1 kHz | 66,40 % → 63,17 % | 3,50 / 10,21 µs → 3,21 / 11,08 µs | 0 → 0 |
| 1 instance, accord tenu, 7 s à 44,1 kHz | 68,35 % → 64,07 % | 2,92 / 23,92 µs → 3,21 / 46,08 µs | 0 → 0 |
| 2 instances, accord tenu, 7 s à 48 kHz | 124,77 % → 124,41 % | 7,00 / 59,50 µs → 7,88 / 59,50 µs | 0 → 0 |
| 2 instances, changements de preset, 20 s à 44,1 kHz | 127,36 % → 128,47 % | 3,50 / 35,58 µs → 3,50 / 44,33 µs | 0 → 0 |
| 2 instances, changements de preset, 45 s à 44,1 kHz, ordre inversé | 125,26 % → 127,37 % | 4,08 / 45,21 µs → 3,79 / 36,17 µs | 0 → 0 |

En pause, le processus du banc consomme 19,7 % de CPU en moins en moyenne, soit 0,35 point d’un cœur. La lecture silencieuse et chaque accord tenu ont été mesurés une fois par build. Sur l’accord tenu, le RMS stéréo passe de 0,1441 à 0,1458 à 44,1 kHz et de 0,1384 à 0,1392 à 48 kHz. La première attaque passe de 30,07 à 30,16 ms à 44,1 kHz et de 31,60 à 32,54 ms à 48 kHz. Le démarrage de deux instances jusqu’à l’état prêt a pris 0,75 à 0,87 s sur la référence et 0,79 à 0,89 s sur le candidat.

Les deux passages avec changement de preset donnent une hausse de 1,11 à 2,11 points de CPU total. Sur 45 s, le RMS passe de 0,0867 à 0,0879. Le nombre d’échantillons au-dessus de la pleine échelle passe de 77 à 4. Aucun échantillon non fini ni appel au-delà de la période du bloc n’a été observé. La campagne établit un gain en pause. L’attribution de l’écart sous charge demanderait des mesures séparées par thread et davantage de répétitions.

Les traces détaillées du moteur au démarrage restent actives dans ces deux builds. Le temps de disponibilité inclut ces traces. Les captures `mpc-short.log`, `mpc-live.log` et `mpc-soak.log`, ainsi que le banc, sont dans `build/cpu-optimization/`.

La recette Q-Link, affichage et réouverture de projet dans l’application MPC attend une installation de bêta et un redémarrage autorisés. Les mesures PERF-01 et PERF-02 ci-dessus couvrent le banc autonome.
