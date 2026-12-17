cmake_minimum_required(VERSION 3.19)
project(Projet_LAOA23_Qt LANGUAGES CXX)

# Qt 6.4 minimum (testé avec Qt 6.4 et 6.12). Le script de déploiement ci-dessous
# n'est généré qu'à partir de Qt 6.5.
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets)
# Outils de traduction (lrelease / lupdate). Facultatif : s'il manque, l'application se
# compile quand même, mais sans la traduction anglaise (elle reste en français).
find_package(Qt6 6.4 QUIET OPTIONAL_COMPONENTS LinguistTools)

# Active automatiquement moc (AUTOMOC), uic (AUTOUIC) et rcc (AUTORCC).
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# Exécutable
#
# Les chemins sont relatifs à CMakeLists.txt (racine du projet) :
#   - les .cpp et le .ui sont dans src/
#   - les .h sont dans include/
# Chaque fichier doit être listé ici pour apparaître dans l'arborescence de
# Qt Creator. Quand vous créez un nouveau fichier, ajoutez-le dans cette liste.
# ---------------------------------------------------------------------------
qt_add_executable(Projet_LAOA23_Qt
    WIN32 MACOSX_BUNDLE

    # --- Interface graphique ---
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.ui
    include/mainwindow.h
    src/langue.cpp
    include/langue.h
    src/dialogespace.cpp
    include/dialogespace.h
    src/dialogclient.cpp
    include/dialogclient.h
    src/dialogreservation.cpp
    include/dialogreservation.h
    src/dialogoption.cpp
    include/dialogoption.h

    # --- Base de données ---

    # --- Modèle : arbre Noeud ---
    src/noeud.cpp
    include/noeud.h
    src/hotel.cpp
    include/hotel.h

    # --- Modèle : espaces ---
    src/espace.cpp
    include/espace.h
    src/chambreSimple.cpp
    include/chambreSimple.h
    src/suite.cpp
    include/suite.h
    src/piecePrivatisable.cpp
    include/piecePrivatisable.h
    include/types.h

    # --- Modèle : clients et réservations ---
    src/client.cpp
    include/client.h
    src/reservation.cpp
    include/reservation.h

    # --- Modèle : options ---
    src/delegueespace.cpp
    include/delegueespace.h
    src/filtrehotel.cpp
    include/filtrehotel.h
    src/persistance.cpp
    include/persistance.h
    src/option.cpp
    include/option.h
    src/navette.cpp
    include/navette.h
    include/parking.h
    include/petitdejeuner.h
    include/piscineprivee.h
)

# Permet d'écrire #include "espace.h" depuis n'importe quel fichier,
# sans préciser le dossier include/.
target_include_directories(Projet_LAOA23_Qt PRIVATE include)

target_link_libraries(Projet_LAOA23_Qt
    PRIVATE
        Qt::Core
        Qt::Widgets
)

# ---------------------------------------------------------------------------
# Traduction (anglais). Les textes sont écrits en français dans le code avec tr().
#  - compiler : les .ts sont transformés en .qm et embarqués (ressource :/i18n/...)
#  - mettre à jour les .ts après avoir changé des textes :
#        cmake --build build --target update_translations
#    (ou, dans Qt Creator : Outils > Externe > Linguist > Mettre à jour les traductions)
#  - traduire : ouvrir translations/Projet_LAOA23_Qt_en.ts avec Qt Linguist.
# ---------------------------------------------------------------------------
if(Qt6LinguistTools_FOUND)
    qt_add_translations(Projet_LAOA23_Qt
        TS_FILES translations/Projet_LAOA23_Qt_en.ts
        RESOURCE_PREFIX /i18n
    )
else()
    message(WARNING "Qt LinguistTools introuvable : l'application sera compilée sans la traduction anglaise.")
endif()

# ---------------------------------------------------------------------------
# Installation / déploiement (généré par l'assistant Qt Creator)
# ---------------------------------------------------------------------------
include(GNUInstallDirs)

install(TARGETS Projet_LAOA23_Qt
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

if(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    qt_generate_deploy_app_script(
        TARGET Projet_LAOA23_Qt
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${deploy_script})
endif()
