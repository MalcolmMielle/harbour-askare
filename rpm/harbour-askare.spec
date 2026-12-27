Name:       harbour-askare

# The bundled Opal modules carry qmldir files, from which rpmbuild would
# generate `Provides: qml(Opal.About)` and friends. Nothing outside this
# package imports them, so do not advertise them as system-provided modules.
%define __provides_exclude_from ^%{_datadir}/.*$

Summary:    Nextcloud Tasks for Sailfish OS
Version:    0.3.1
Release:    9
License:    GPLv3
URL:        https://github.com/fravaccaro/harbour-askare
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   sailfish-components-webview-qt5
Requires:   sailfishsecretsdaemon
Requires:   sailfishsecretsdaemon-secretsplugins-default
Requires:   nemo-qml-plugin-notifications-qt5
Requires:   systemd-user-session-targets
# A link shared to the app is read off the session bus through Nemo.DBus.
Requires:   nemo-qml-plugin-dbus-qt5
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(sailfishsecrets)
BuildRequires:  pkgconfig(nemonotifications-qt5)
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5DBus)
BuildRequires:  pkgconfig(Qt5Network)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Sql)
BuildRequires:  desktop-file-utils
BuildRequires:  qt5-qttools-linguist

%description
Askare lists and edits Nextcloud Tasks over CalDAV. Sign in through the
server's own page, then keep the lists on the device. A user service syncs
them and announces task reminders while the app is closed.

%if 0%{?_chum}
Title: Askare
Type: desktop-application
DeveloperName: fravaccaro
Categories:
 - Office
 - Network
Custom:
  Repo: https://github.com/fravaccaro/harbour-askare
PackageIcon: https://raw.githubusercontent.com/fravaccaro/harbour-askare/main/icons/172x172/harbour-askare.png
Links:
  Homepage: https://github.com/fravaccaro/harbour-askare
  Bugtracker: https://github.com/fravaccaro/harbour-askare/issues
%endif

%prep
%setup -q -n %{name}-%{version}

%build
mkdir -p build-gui build-daemon
cd build-gui
%qmake5 ../harbour-askare.pro "APP_VERSION=%{version}"
%make_build
cd ../build-daemon
%qmake5 ../daemon/askare-daemon.pro "APP_VERSION=%{version}"
%make_build
cd ..

%install
make -C build-gui install INSTALL_ROOT=%{buildroot}
make -C build-daemon install INSTALL_ROOT=%{buildroot}

strip --strip-unneeded %{buildroot}%{_bindir}/%{name} \
    %{buildroot}%{_bindir}/askare-daemon

mkdir -p %{buildroot}%{_prefix}/lib/systemd/user/user-session.target.wants
ln -s ../askare-daemon.service \
    %{buildroot}%{_prefix}/lib/systemd/user/user-session.target.wants/askare-daemon.service

desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_bindir}/askare-daemon
%{_prefix}/lib/systemd/user/askare-daemon.service
%{_prefix}/lib/systemd/user/user-session.target.wants/askare-daemon.service
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
