cmake_minimum_required(VERSION 3.20)

set(BACKEND_SOURCES
    main_server.cpp
    server/http_server.h
    server/http_server.cpp
    server/websocket_server.h
    server/websocket_server.cpp
    handlers/shot_handler.h
    handlers/shot_handler.cpp
    handlers/bid_handler.h
    handlers/bid_handler.cpp
    handlers/auth_handler.h
    handlers/auth_handler.cpp
    handlers/project_handler.h
    handlers/project_handler.cpp
    handlers/notification_handler.h
    handlers/notification_handler.cpp
    middleware/auth_middleware.h
    middleware/auth_middleware.cpp
    services/bid_service.h
    services/bid_service.cpp
    services/notification_service.h
    services/notification_service.cpp
    services/email_service.h
    services/email_service.cpp
    services/license_service.h
    services/license_service.cpp
    services/update_service.h
    services/update_service.cpp
)

add_executable(BBStudioServer ${BACKEND_SOURCES})

target_include_directories(BBStudioServer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared
)

target_link_libraries(BBStudioServer PRIVATE
    bb_shared
    Qt6::Core
    Qt6::Network
    Qt6::WebSockets
    Qt6::Sql
    Qt6::Concurrent
)

set_target_properties(BBStudioServer PROPERTIES
    CXX_STANDARD 17
    OUTPUT_NAME  "BBStudioServer"
)

install(TARGETS BBStudioServer
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
