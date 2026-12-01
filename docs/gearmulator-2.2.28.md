# Migration de Xenia vers Gearmulator 2.2.28

La référence `42e3ffe` contient les optimisations de Xenia avec Gearmulator 2.2.20, dont la synchronisation au tempo de la MPC. Le commit `56fe3fe` actualise le moteur et reporte les adaptations MPC. La [provenance](../src/VENDORED.md) indique les révisions amont et les changements conservés.

Le banc utilise une MPC One Gen 2 sous MPC OS 3.10.1.12, la ROM XT 2.33 et des blocs de 128 trames. Les binaires AArch64 Release sont compilés avec Zig 0.17.1 pour Cortex-A55, glibc 2.36 et le MPC Plugin SDK 1.1 (`c2a720c`). L’édition de liens retire les symboles non nécessaires à l’exécution.

| Binaire | SHA-256 |
| --- | --- |
| Référence optimisée 2.2.20 | `bc414e3f6d06f927133c083cc03f4ef184b12a8b85bdebf2a9fe61ecba0b8ce6` |
| Candidat 2.2.28 du banc A/B | `3a6818d37388d8c4b9624fe37a35a5753cbb85296d28c1b4c0d70d40bab43e16` |
| Candidat 2.2.28 avec finalisation C++ à la fermeture du module | `f8a690ca1ec8f117729d7b200489d5eb1f7cf1dbdc527897586a69f6ecd4a79e` |

## Banc A/B sur la MPC

Le CPU rapporte le temps de tous les threads du processus à un cœur. Le PSS est celui du banc VST autonome, sans skin chargé. La colonne « Décrochages » donne la somme des incréments des compteurs de chaque instance pendant la fenêtre mesurée, après deux secondes de chauffe.

| Scénario | CPU référence → candidat | PSS référence → candidat | Décrochages référence → candidat |
| --- | ---: | ---: | ---: |
| Pause, 2 instances à 44,1 kHz, deux prises de 5 s | 1,245–1,248 % → 1,313–1,315 % | 257,93–258,81 → 259,51–259,52 Mio | 0 → 0 |
| Accord, 1 instance à 44,1 kHz, 5 s | 57,90 % → 65,63 % | 131,55 → 131,96 Mio | 1 → 0 |
| Accord, 2 instances à 48 kHz, 5 s | 119,87 % → 123,27 % | 258,86 → 259,58 Mio | 53 → 7 |
| Changements de preset, 2 instances à 44,1 kHz, 12 s | 92,12 % → 112,25 % | 258,96 → 259,64 Mio | 2 381 → 1 458 |
| Pause, 4 instances à 48 kHz, 2 s | 2,447 % → 2,413 % | 512,46 → 513,76 Mio | 0 → 0 |

Les mesures en jeu varient entre les prises. Un passage diagnostique distinct à une instance donne 64,20 % pour la référence et 67,69 % pour le candidat, avec une attaque à 29,21 ms sur chaque binaire et aucun décrochage. Aucun callback mesuré n’a dépassé la période du bloc pendant le banc A/B. Toutes les mesures de pages verrouillées reviennent à zéro après fermeture des instances. Le coût CPU en jeu reste à confirmer sur des prises plus longues et répétées.

## Vérifications du candidat

- `xenia_dsp_memory_test` et `device_test` passent sur les deux versions. Ils couvrent notamment les alias, le repli MMU, les échecs de montage, l’invalidation JIT et interpréteur, l’horloge du transport et le repli MIDI externe.
- `xenia_engine_test` passe sur les deux moteurs avec la ROM XT 2.33. Il couvre les notes, les banques, le rappel de presets et la restauration pendant le démarrage. Le banc VST confirme l’UID `XenA`, l’ordre des 391 paramètres, les 65 emplacements de programme et la lecture croisée d’un chunk MPCP contenant un état historique synthétique.
- Un `dlclose` suivi de la sortie du processus plantait sur les deux binaires liés par Zig. Ces modules déclaraient des destructeurs C++ sans entrée `FINI_ARRAY`. Le candidat final ajoute cette finalisation pour le build Zig Linux. Le test VST croisé et deux sorties après `dlclose` passent sur la MPC. Avec une instance à 44,1 kHz et deux à 48 kHz, les prises finales de trois secondes donnent zéro décrochage et une attaque de 30,34 et 32,60 ms. Le PSS après déchargement est respectivement de 3,08 et 9,25 Mio, avec zéro page verrouillée.
- Le paquet final embarque exactement ce binaire ARM64. Le validateur SDK retourne zéro erreur et les 508 avertissements connus de géométrie Q-Link. Le TUI régénéré a la même empreinte SHA-256 que le skin optimisé précédent (`7a5c08fce7df19e9c3b1ae85129e7024a74821827342654d012fe5e43112ef0d`).

La campagne s’est déroulée dans un répertoire temporaire avec la ROM déjà présente. La recette dans l’application MPC, la réouverture d’un vrai projet avec automation et le rendu **Bounce to Audio Track** dans l’Arrangeur restent à effectuer.
