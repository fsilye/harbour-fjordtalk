# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0

Name:       harbour-fjordtalk

Summary:    Mattermost client for Sailfish OS
Version:    0.52.1
Release:    1
License:    Apache-2.0
URL:        https://github.com/fsilye/harbour-fjordtalk
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   sailfish-components-webview-qt5
Requires:   qt5-qtdeclarative-import-sensors
Requires:   qt5-qtdeclarative-import-multimedia
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5DBus)
BuildRequires:  pkgconfig(Qt5Network)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  qt5-qttools-linguist
BuildRequires:  desktop-file-utils
BuildRequires:  cmake

%description
FjordTalk is a native Mattermost client for Sailfish OS, based on the
official Mattermost Mobile app. Log in with username and password, with
multi-factor authentication or through SSO (GitLab, Google, Entra ID,
OpenID Connect, SAML) inside the app or in the web browser, and see the
teams you belong to.

%if 0%{?_chum}
Title: FjordTalk
Type: desktop-application
DeveloperName: Frank Paul Silye
Categories:
 - Network
 - Chat
Custom:
  Repo: https://github.com/fsilye/harbour-fjordtalk
PackageIcon: https://raw.githubusercontent.com/fsilye/harbour-fjordtalk/main/icons/harbour-fjordtalk.svg
Links:
  Homepage: https://github.com/fsilye/harbour-fjordtalk
  Bugtracker: https://github.com/fsilye/harbour-fjordtalk/issues
AIRating: V
%endif

%prep
%setup -q -n %{name}-%{version}

%build
%cmake -DAPP_VERSION=%{version}
%make_build

%install
%make_install

desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
