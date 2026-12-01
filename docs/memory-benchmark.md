# RAM de Xenia sur MPC

Campagne du 1er décembre 2026. Xenia cible les MPC Gen 2 en AArch64 (`file64`), avec le SDK 1.1 révision `c2a720c`. La référence de code est `4b527f7`. Les binaires A/B sont des builds Release avec Zig, Cortex-A55 et une cible glibc 2.36.

| Mesure locale | Référence | Candidat |
|---|---:|---:|
| Tampon de secours DSP alloué en permanence avec MMU fonctionnelle | 33 Mio par instance | 0 |
| Cache d’opcodes de l’interpréteur sur le chemin JIT ARM64 | 6 Mio par instance | 0 tant que l’interpréteur reste inutilisé |
| Réservation initiale de pointeurs du pool de blocs JIT | 512 Kio par instance | Croissance à la demande |
| PNG référencés dans le skin | 1 570 | 796 |
| Surfaces RGBA des PNG référencés, une copie par fichier | 192,1 Mio | 157,5 Mio |

Les trois premières lignes décrivent des tailles d’allocation. Le tampon de secours reste disponible en cas d’échec MMU. La fenêtre DSP virtuelle de 192 Mio modélise les trois espaces X, Y et P. Elle est réservée sans droits d’accès avant le mapping et libérée en entier. Les vues de débordement aliasent un bloc physique de 4 Mio qui peut rester absent de la RAM avant le premier accès. Le coût graphique de 34,7 Mio évités est un calcul à quatre octets par pixel. Le PSS, les pages verrouillées et le cache réel de l’hôte restent à mesurer.

### Artefacts et contrôles

| SHA-256 | Référence | Candidat |
|---|---|---|
| ELF ARM64 | `87c704164aaf9c89ecff60dd716d9d6802664996b7ad1a70641699bdeb57f9a0` | `e739282bc23c78f2bdee9a514e957ff33bcce80e145767cfbe84a35fec2fd6a8` |
| TUI.json | `933d339db9b345edf29ecd9765cd47c2ed36d8591313677708fd06b536a0bef2` | `0415c278179341bff40a2e8a7df93e8008811893a525ca09e382853bb9ca76e6` |

Les deux TUI sont identiques après résolution des références PNG vers le SHA-256 de leur contenu. La comparaison préserve les clés JSON répétées. Les fichiers Q-Links sont identiques octet pour octet. Le module ELF64 AArch64 exporte `VSTPluginMain` et déclare `libc.so.6` et `libm.so.6`.

| Contrôle | Résultat |
|---|---|
| BLD-02 · Release ARM64 | Réussi. La référence et le candidat obtiennent chacun zéro erreur et les mêmes 508 avertissements au validateur SDK. |
| LIF-01/LIF-02 · sonde Linux | Exécutable ARM64 compilé. Exécution bloquée sur le poste Windows sans distribution WSL. |
| AUD-01/AUD-03 · moteur avec ROM | Exécutable ARM64 compilé. Test bloqué par l’absence de ROM XT locale et d’un environnement d’exécution ARM64 accessible. |
| LIF-01/LIF-02 · cache et RAM dans MPC | Bloqué. La tentative de connexion SSH à la Live III documentée a expiré. Aucun relevé matériel pour le candidat. |

### Exécution Linux et MPC

Le test `xenia_dsp_memory_test` s’exécute sous Linux sans ROM. Il couvre un échec de création du backing store, un montage partiel, le repli sans MMU, trois cycles de quatre DSP, les alias X/Y/P, les pages de débordement et l’invalidation d’une instruction en JIT puis dans l’interpréteur.

```sh
cmake --build <build-linux> --target xenia_dsp_memory_test
<build-linux>/xenia_dsp_memory_test
```

Le banc matériel commence sur la Live III avec la version de firmware réellement installée, puis sur une MPC Gen 2 de 4 Go si disponible. Utiliser le même support, la même ROM, les mêmes banques et le même projet pour chaque comparaison. Relever la fréquence, la taille de bloc et les empreintes des fichiers réellement chargés.

1. Utiliser le skin de référence et comparer les deux binaires. À froid, relever l’état vide, le pic du premier chargement, l’état stabilisé en lecture et les mêmes étapes avec 2 et 4 instances. Monter à 8 si la charge le permet. Revenir à zéro instance et mesurer immédiatement, puis après 60 secondes. Refaire trois cycles à chaud et ouvrir un projet à plusieurs instances.
2. Conserver le même binaire pour comparer les skins. Relever le cache avant ouverture, sur PLAY, après visite de tous les onglets et menus, puis après fermeture. Vérifier les touches, Q-Links, listes et le changement de thème.
3. Enregistrer `MemAvailable`, `Shmem` et `Mlocked` dans `/proc/meminfo`, puis RSS, PSS, Locked et hugetlb dans `/proc/<pid>/smaps_rollup`. Relever la taille de `/var/volatile/tmp/filmstrips` si présent, les mappings DSP et du plugin, les threads et les descripteurs. Utiliser un instrument témoin si la rétention persiste après le déchargement du plugin.
4. Tester la lecture, les accords, changements de sons et automatisations, la recharge d’un projet, puis le retrait d’une instance pendant que l’autre joue. Répéter pendant le démarrage et le changement de son. Tester le rendu sur piste audio si le workflow du projet le prévoit.

Critères A/B à confirmer sur la machine. Le pic et le coût marginal doivent baisser au-delà de la variation des répétitions. Les ressources DSP doivent disparaître après la dernière suppression. La mémoire disponible doit rester au-dessus du minimum observé avec la référence pour la même charge. Le temps de démarrage et les décrochages doivent rester dans la plage mesurée sur la référence pour le même projet.

### Réduction des surfaces graphiques

La référence de cette comparaison est le skin déjà dédupliqué (796 PNG). Les paquets de contrôle utilisent tous le même ELF ARM64 candidat, SHA-256 `e739282bc23c78f2bdee9a514e957ff33bcce80e145767cfbe84a35fec2fd6a8`.

| Surfaces RGBA uniques | Référence dédupliquée | Molette rotative | Molette à 24 images |
|---|---:|---:|---:|
| Fonds des onglets | 61,33 Mio | 35,69 Mio | 35,69 Mio |
| Gros bouton de PLAY | 28,13 Mio | 0,66 Mio | 10,55 Mio |
| Autres potentiomètres | 14,33 Mio | 4,68 Mio | 4,68 Mio |
| Menus de sélection | 43,00 Mio | 0,29 Mio | 0,29 Mio |
| Autres images | 10,69 Mio | 10,69 Mio | 10,69 Mio |
| **Total** | **157,47 Mio** | **52,01 Mio** | **61,90 Mio** |
| PNG référencés | 796 | 461 | 460 |

Dans ces deux variantes expérimentales, le gros bouton utilisait `RotatingImage` ou 24 images et les autres potentiomètres utilisaient 33 images. Les onglets réutilisent un châssis par thème et superposent des découpes de l'art original. PLAY conserve son fond spécifique. Les menus réutilisent les images de bordure par dimension, dessinent les aplats nativement et placent les libellés sous les boutons. Un trait sombre et un point marquent l'option active.

**BLD-02 et UI-01, contrôles locaux réussis.** Le validateur SDK 1.1 révision `c2a720c` donne zéro erreur et les mêmes 508 avertissements de géométrie Q-Link sur les deux variantes et sur la référence. Les 28 fonds d'onglets recomposés, sous-onglets et deux thèmes compris, correspondent pixel pour pixel à la référence. Les fichiers Q-Links sont identiques octet pour octet. Les 636 boutons de sélection conservent leurs identifiants, affectations et rectangles tactiles. Les PNG référencés se décodent et les deux archives ont été relues intégralement.

| Empreinte SHA-256 du TUI.json | Valeur |
|---|---|
| Référence dédupliquée | `0415c278179341bff40a2e8a7df93e8008811893a525ca09e382853bb9ca76e6` |
| Molette rotative | `2550a7b60253328ea7448739002a35d4af14680a812fa5c2d374fac8fb12522c` |
| Molette à 24 images | `88883c217b26a07084c7c1f57d64d589c378eed7119a2bed4f31a09e4d0dd316` |

**UI-02, PAR-02 et mémoire sur MPC, en attente.** La MPC One Gen 2 répond en SSH. Les trois skins sont disponibles dans des paquets locaux de bêta isolée (`XenG`), avec le même ELF ARM64, SHA-256 `ea82a7677a64ea50bbaefcb51d12aae2dc6fd6cde7fe42aa28ef634ce3ca50fa`. La recette attend l'autorisation d'installer cette bêta et de relancer l'application.

Les calculs supposent une copie RGBA par PNG unique. Relever les compteurs d'hôte et le cache avec le même projet, le même ELF et le même thème. Mesurer à froid avant le chargement, à l'ouverture de PLAY, après visite des onglets et menus, puis après fermeture. Vérifier la course du repère, le toucher au centre et aux bords des options, la fermeture des menus, les deux thèmes et les Q-Links physiques.

### Skin optimisé avec animations d’origine

Le générateur produit le skin optimisé avec les sept bandes d’animation d’origine, soit 101 images pour les potentiomètres et 64 pour la molette PLAY. Le châssis partagé et les menus optimisés sont ceux de la variante à 24 images. Les 460 PNG référencés totalisent **89,12 Mio de surfaces RGBA** contre 157,47 Mio pour la référence dédupliquée, soit **68,35 Mio de moins**.

**BLD-02 et UI-01, contrôles locaux réussis.** Les sept bandes d’animation et les 28 fonds recomposés sont identiques pixel pour pixel à la référence. Les définitions des 50 menus sont identiques à celles du skin optimisé précédent. Les Q-Links sont identiques octet pour octet. Le validateur SDK 1.1 renvoie zéro erreur et les 508 avertissements existants. L’archive a été relue intégralement.

Le paquet reprend le binaire ARM64 de la campagne CPU (`436c5106d6dbfb2feda40ab8e2fec006d0715cbd2713cdb01648e275ae60b8c5`). Son `TUI.json` a pour SHA-256 `7a5c08fce7df19e9c3b1ae85129e7024a74821827342654d012fe5e43112ef0d`. La recette de ce paquet dans l’application MPC reste à effectuer.
