target_sources(lumshot PRIVATE
    lumshot.h
    lumshotdaemon.h
    qguiappcurrentscreen.h
)

target_sources(lumshot PRIVATE
    capturerequest.cpp
    lumshot.cpp
    lumshotdaemon.cpp
    qguiappcurrentscreen.cpp
)

if (UNIX AND NOT APPLE)
target_sources(lumshot PRIVATE
    lumshotdbusadapter.h
    lumshotdbusadapter.cpp
)
endif ()

if (USE_KDSINGLEAPPLICATION)
if (NOT WIN32)
target_sources(lumshot PRIVATE
    signaldaemon.h
    signaldaemon.cpp
)
endif ()
endif ()

if (WIN32)
    target_sources(lumshot PRIVATE globalshortcutfilter.h globalshortcutfilter.cpp)
endif ()
