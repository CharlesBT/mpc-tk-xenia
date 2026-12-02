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

## Reprise des optimisations CPU et RAM

La nouvelle référence est le module 2.2.28 avec finalisation C++ (`5449791`, SHA-256 `f8a690ca1ec8f117729d7b200489d5eb1f7cf1dbdc527897586a69f6ecd4a79e`). Elle sert à isoler les changements sans modifier la version de Gearmulator au cours de l’A/B.

Le relevé préliminaire à deux instances sur la One Gen 2 a trouvé les deux DSP sur le cœur 4, les deux producteurs audio sur le cœur 5 et les deux MC68331 sur le cœur 6. Deux prises de neuf secondes à 48 kHz ont donné 124,58 % d’un cœur pour zéro décrochage et 85,55 % pour 2 149 décrochages. Les prises ont livré des quantités d’audio différentes. L’essai préliminaire de déplacement des threads a été interrompu avant la fin des répétitions.

Le candidat CPU affecte chaque DSP au cœur rapide le moins occupé par des DSP de Xenia. Il répartit aussi le producteur audio et le MC68331 de la même instance sur les cœurs disponibles. Le placement respecte le masque hérité du processus hôte et réserve le dernier cœur rapide pour la MPC lorsque la topologie le permet. L’affichage CPU lit l’horloge du DSP de l’instance au lieu de cumuler les threads DSP du processus.

Les deux interfaces ESSI réservent chacune des files d’entrée et de sortie. Avec 32 768 trames, ces quatre files occupent environ 80,5 Mio par DSP en AArch64. Le candidat à 4 096 trames réduit cette allocation d’environ 70,4 Mio par instance à un DSP. Le moteur produit par blocs de 128 trames, le XT découpe les requêtes matérielles à 1 024 trames et la limite de latence interne suit la demi-capacité de la file. Le gain de PSS et le pic de chargement restent à mesurer sur le candidat.

Le test local Windows des files ESSI a vérifié 64 tours de chaque file, en entrée et en sortie, avec des lectures groupées de 2 048 trames et contrôle de l’ordre des échantillons. Le banc avec ROM et les sondes ARM64 attendent l’exécution sur la MPC.

| Build ARM64 Release | SHA-256 du module |
|---|---|
| RAM seule | `546869f89cfef9aa96e045646f5279ae99e39f3e26b83212d776a552901eb20f` |
| RAM et CPU | `3fa21f302bb5a79447d86d2cd54d57082f3a43907e749d80e8fc56e5e9da45ec` |

BLD-02 passe sur les deux builds Zig AArch64. Le validateur SDK 1.1 donne zéro erreur et les 508 avertissements connus de géométrie Q-Link. Les deux modules exportent `VSTPluginMain`, déclarent `libc.so.6` et `libm.so.6` et conservent la section de finalisation. Le skin a la même empreinte que celle de la campagne précédente.

### Campagne sur MPC à lancer après accord

| Étape | Scénarios et relevés |
|---|---|
| Banc autonome en répertoire temporaire | One Gen 2, ROM XT 2.33 existante, 128 trames, 44,1 et 48 kHz. Comparer la référence, le candidat RAM seul et le candidat RAM + CPU. Exécuter les sondes mémoire DSP, moteur avec ROM, horloge du transport et compatibilité d’état VST. |
| CPU et audio · PERF-01, PERF-02 | Prises A/B alternées, avec deux secondes de chauffe. Mesurer en pause, en accord tenu et en changements de preset. Couvrir une, deux et quatre instances selon la charge. Relever CPU du processus et des DSP, p99 et maximum du callback, décrochages, niveaux et attaque. Comparer aux périodes de 2,90 ms et 2,67 ms selon la fréquence. Contrôler le placement et le retrait d’une instance pendant que l’autre joue. |
| RAM et cycle de vie · LIF-01, LIF-02 | Relever PSS, pic RSS, pages verrouillées et mémoire système à vide, au chargement, en régime établi et après retrait et déchargement. Comparer une, deux et quatre instances, répéter les ouvertures et fermetures et contrôler le résidu après 60 s. Garder le même skin pour la comparaison moteur. |
| Application MPC · AUD-04, AUD-05, PAR-02, STA-04, UI-02 | Vérifier le chargement, les contrôles tactiles et Q-Link, la lecture au tempo du projet et après déplacement du curseur, puis sauvegarder et rouvrir un projet avec automation. Effectuer un **Bounce to Audio Track**, couper la piste source et vérifier la position, la durée et la lecture du rendu après réouverture. Mesurer séparément la RAM et le cache graphique avec le skin ouvert et fermé. Cette étape utilise une installation de bêta et un redémarrage autorisés. |
