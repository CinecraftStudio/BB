cmake_minimum_required(VERSION 3.20)

add_library(bb_shared STATIC
    models/shot_model.h
    models/shot_model.cpp
    models/artist_model.h
    models/artist_model.cpp
    models/project_model.h
    models/project_model.cpp
    models/sequence_model.h
    models/sequence_model.cpp
    models/bid_engine.h
    models/bid_engine.cpp
    models/heatmap_engine.h
    models/heatmap_engine.cpp
    utils/logger.h
    utils/logger.cpp
    utils/config.h
    utils/config.cpp
    utils/license_manager.h
    utils/license_manager.cpp
    utils/crypto_utils.h
    utils/crypto_utils.cpp
    network/api_client.h
    network/api_client.cpp
    network/websocket_client.h
    network/websocket_client.cpp
    database/db_manager.h
    database/db_manager.cpp
    database/sqlite_cache.h
    database/sqlite_cache.cpp
)

target_include_directories(bb_shared PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(bb_shared PUBLIC
    Qt6::Core
    Qt6::Network
    Qt6::WebSockets
    Qt6::Sql
)

if(HAS_MONGO)
    target_link_libraries(bb_shared PUBLIC mongo::mongocxx_shared bson::bsoncxx_shared)
endif()

set_target_properties(bb_shared PROPERTIES
    CXX_STANDARD 17
    POSITION_INDEPENDENT_CODE ON
)
