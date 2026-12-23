qt_internal_add_plugin(QNeo9IntegrationPlugin
    OUTPUT_NAME qneo9
    PLUGIN_TYPE platforms
    DEFAULT_IF "neo9" IN_LIST QT_QPA_PLATFORMS
    SOURCES
        qneo9.cpp qneo9.h
    LIBRARIES
        Qt::Core
        Qt::CorePrivate
        Qt::Gui
        Qt::GuiPrivate
)
