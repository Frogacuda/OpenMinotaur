if(NOT WIN32 AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "MINO_DESKTOP_PACKAGE requires Windows, macOS or Linux")
endif()
get_target_property(_mino_sdl_type SDL3::SDL3 TYPE)
if(NOT _mino_sdl_type STREQUAL "STATIC_LIBRARY")
    message(FATAL_ERROR "Desktop packages require static SDL3. With SDL3 source, set SDL_STATIC=ON and SDL_SHARED=OFF.")
endif()

function(mino_install_desktop_app target title)
    if(APPLE)
        set_target_properties(${target} PROPERTIES
            MACOSX_BUNDLE TRUE
            OUTPUT_NAME "${title}"
            MACOSX_BUNDLE_BUNDLE_NAME "${title}"
            MACOSX_BUNDLE_GUI_IDENTIFIER "org.openminotaur.${target}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
    endif()
    install(TARGETS ${target}
        RUNTIME DESTINATION "." COMPONENT minotaur-desktop
        BUNDLE DESTINATION "." COMPONENT minotaur-desktop)
endfunction()

install(FILES LICENSE.txt THIRD-PARTY-NOTICES.txt RELEASE-NOTES.md
    DESTINATION "." COMPONENT minotaur-desktop)
install(DIRECTORY LICENSES DESTINATION "." COMPONENT minotaur-desktop)
