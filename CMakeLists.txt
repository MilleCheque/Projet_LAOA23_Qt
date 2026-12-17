cmake_minimum_required(VERSION 3.19)
project(Projet_LAOA23_Qt LANGUAGES CXX)

# Qt 6.5 minimum (qt_generate_deploy_app_script avec OUTPUT_SCRIPT en a besoin).
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets LinguistTools)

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

    # --- Base de données ---
    src/database.cpp
    include/database.h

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

# ---------------------------------------------------------------------------
# Traductions
# ---------------------------------------------------------------------------
qt_add_translations(
    TARGETS Projet_LAOA23_Qt
    TS_FILES Projet_LAOA23_Qt_fr_FR.ts
)

target_link_libraries(Projet_LAOA23_Qt
    PRIVATE
        Qt::Core
        Qt::Widgets
)

# ---------------------------------------------------------------------------
# Installation / déploiement (généré par l'assistant Qt Creator)
# ---------------------------------------------------------------------------
include(GNUInstallDirs)

install(TARGETS Projet_LAOA23_Qt
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Projet_LAOA23_Qt
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
