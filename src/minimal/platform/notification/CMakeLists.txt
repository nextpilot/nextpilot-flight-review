# ps_notification_service（VSCode platform/notification 对位）：有界通知推送。
add_library(ps_notification_service STATIC
    src/NotificationService.cpp
    include/notification/INotificationService.h
    include/notification/NotificationService.h
)
target_include_directories(ps_notification_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_notification_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_notification_service PROPERTIES AUTOMOC ON CXX_STANDARD 17)
