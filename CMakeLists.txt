# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.5)
project(harbour-fjordtalk CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Passed by the RPM spec (-DAPP_VERSION=%{version}).
set(APP_VERSION "dev" CACHE STRING "Application version shown in the app")

find_package(Qt5 COMPONENTS Core DBus Network Qml Gui Quick LinguistTools REQUIRED)

include(FindPkgConfig)
pkg_search_module(SAILFISH sailfishapp REQUIRED)

add_executable(harbour-fjordtalk
    src/main.cpp
    src/core/Agent.cpp
    src/core/Alert.cpp
    src/core/ApiError.cpp
    src/core/DownloadName.cpp
    src/core/Draft.cpp
    src/core/EmojiData.cpp
    src/core/EndTime.cpp
    src/core/CalendarEvents.cpp
    src/core/Channel.cpp
    src/core/ChannelName.cpp
    src/core/CompletionWord.cpp
    src/core/DavXml.cpp
    src/core/ICalendar.cpp
    src/core/LoginOptions.cpp
    src/core/Markdown.cpp
    src/core/MessageAttachment.cpp
    src/core/MarkdownDocument.cpp
    src/core/CallPageWriter.cpp
    src/core/PdfPageWriter.cpp
    src/core/SafeLink.cpp
    src/core/Mentions.cpp
    src/core/Pkce.cpp
    src/core/RandomBytes.cpp
    src/core/RichTextHelper.cpp
    src/core/Post.cpp
    src/core/PostPriority.cpp
    src/core/ScheduledPost.cpp
    src/core/ServerUrl.cpp
    src/core/ShareRules.cpp
    src/core/Skill.cpp
    src/core/SlashCommand.cpp
    src/core/SidebarCategory.cpp
    src/core/UserDetails.cpp
    src/core/Sso.cpp
    src/core/WorkingHours.cpp
    src/network/AccountClients.cpp
    src/network/ApiClient.cpp
    src/network/AuthorizedNetworkFactory.cpp
    src/network/EmojiCache.cpp
    src/network/EventStream.cpp
    src/network/FileDownload.cpp
    src/network/NextcloudClient.cpp
    src/network/UserDirectory.cpp
    src/network/WebSocketClient.cpp
    src/auth/AccountStore.cpp
    src/auth/NextcloudAccount.cpp
    src/auth/Session.cpp
    src/models/PeopleSearch.cpp
    src/models/ChannelDirectory.cpp
    src/models/ReactionsModel.cpp
    src/models/UserProfile.cpp
    src/models/AccountsModel.cpp
    src/models/AgentChat.cpp
    src/models/AgentsModel.cpp
    src/models/AttachmentQueue.cpp
    src/models/ChannelConversion.cpp
    src/models/CustomStatus.cpp
    src/models/ChannelFilesModel.cpp
    src/models/ChannelInfo.cpp
    src/models/ChannelMembersModel.cpp
    src/models/ChannelsModel.cpp
    src/models/DocumentView.cpp
    src/models/EmojiModel.cpp
    src/models/FileDownloads.cpp
    src/models/LatestMention.cpp
    src/models/MyProfile.cpp
    src/models/NextcloudCalendars.cpp
    src/models/NextcloudFilesModel.cpp
    src/models/NextcloudShare.cpp
    src/models/PostsModel.cpp
    src/models/MessageListModel.cpp
    src/models/SavedMessagesModel.cpp
    src/models/SearchModel.cpp
    src/models/SkillsModel.cpp
    src/models/SuggestionsModel.cpp
    src/models/TeamsModel.cpp
    src/models/UnifiedUnreadsModel.cpp
    src/platform/AppLock.cpp
    src/platform/AppSettings.cpp
    src/platform/CameraLauncher.cpp
    src/platform/FreezeWatcher.cpp
    src/platform/UrlHandler.cpp
    src/sync/AccountAlerts.cpp
    src/sync/AgentAnswers.cpp
    src/sync/AutoAway.cpp
    src/sync/CategorySync.cpp
    src/sync/DraftSync.cpp
    src/sync/Integrations.cpp
    src/sync/MeetingStatus.cpp
    src/sync/NextcloudStatus.cpp
    src/sync/Notifications.cpp
    src/sync/SavedPosts.cpp
    src/sync/ScheduledPosts.cpp
    src/sync/ServerFeatures.cpp
    src/sync/Rewriter.cpp
    src/sync/ChatStarter.cpp
    src/sync/CommandRunner.cpp
    src/sync/ChannelActions.cpp
    src/sync/ServerStatuses.cpp
    src/sync/Summaries.cpp
    src/sync/CallsWatcher.cpp
    src/platform/CallMeter.cpp
    src/platform/Ringer.cpp
    src/sync/TypingWatcher.cpp
    src/sync/UserStatuses.cpp
)
target_include_directories(harbour-fjordtalk PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SAILFISH_INCLUDE_DIRS}
)
# The names of our functions in the call stacks of FreezeWatcher.
set_target_properties(harbour-fjordtalk PROPERTIES ENABLE_EXPORTS ON)
target_compile_definitions(harbour-fjordtalk PRIVATE
    APP_VERSION="${APP_VERSION}"
    QT_NO_CAST_FROM_ASCII
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
target_link_libraries(harbour-fjordtalk
    Qt5::Quick
    Qt5::Network
    Qt5::DBus
    ${SAILFISH_LDFLAGS}
)

# Translations: translations/harbour-fjordtalk-<lang>.ts -> .qm
file(GLOB TsFiles "translations/*.ts")
qt5_add_translation(QmFiles ${TsFiles})
add_custom_target(translations ALL DEPENDS ${QmFiles})

install(TARGETS harbour-fjordtalk RUNTIME DESTINATION bin)
install(DIRECTORY qml DESTINATION share/harbour-fjordtalk)
install(DIRECTORY emoji DESTINATION share/harbour-fjordtalk)
install(DIRECTORY pdf DESTINATION share/harbour-fjordtalk)
install(DIRECTORY calls DESTINATION share/harbour-fjordtalk)
install(DIRECTORY sounds DESTINATION share/harbour-fjordtalk)
install(FILES ${QmFiles} DESTINATION share/harbour-fjordtalk/translations)
install(FILES LICENSE NOTICE DESTINATION share/harbour-fjordtalk)
install(FILES harbour-fjordtalk.desktop DESTINATION share/applications)
foreach(size 86x86 108x108 128x128 172x172)
    install(FILES icons/${size}/harbour-fjordtalk.png
            DESTINATION share/icons/hicolor/${size}/apps)
endforeach()

# Lists non-compiled files in Qt Creator.
file(GLOB_RECURSE QmlFiles "qml/*.qml" "qml/*/qmldir")
add_custom_target(distfiles
    SOURCES
        harbour-fjordtalk.desktop
        rpm/harbour-fjordtalk.spec
        rpm/harbour-fjordtalk.changes
        ${QmlFiles}
        ${TsFiles})
