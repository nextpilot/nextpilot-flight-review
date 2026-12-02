# ps_notification（VSCode platform/notification 对位）：有界通知推送。
add_library(ps_notification STATIC
    src/NotificationService.cpp
    include/notification/INotificationService.h
    include/notification/NotificationService.h
)
target_include_directories(ps_notification PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_notification PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_notification PROPERTIES AUTOMOC ON)
