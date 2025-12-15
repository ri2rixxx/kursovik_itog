cmake_minimum_required(VERSION 3.10)
project(memory_game)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

find_package(SFML 2.5 COMPONENTS system window graphics audio REQUIRED)
find_package(SQLite3 REQUIRED)

add_executable(memory_game
    src/main.cpp
    src/Game.cpp
    src/Card.cpp
    src/Player.cpp
    src/Database.cpp
    src/Achievement.cpp
    src/UserManager.cpp
    src/GUI/Button.cpp
    src/GUI/CardSprite.cpp
    src/GUI/Menu.cpp
    src/Audio/SoundManager.cpp
    src/Audio/MusicPlayer.cpp
    src/ContactForm.cpp
    src/EmailSender.cpp
)

target_include_directories(memory_game PRIVATE include)

target_link_libraries(memory_game
    sfml-system
    sfml-window
    sfml-graphics
    sfml-audio
    ${SQLite3_LIBRARIES}
    pthread
)
