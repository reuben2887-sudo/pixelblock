%global debug_package %{nil}

Name:           pixelblock
Version:        2.1.0
Release:        1
Summary:        Six 8-bit mini games in one window
License:        MIT
Group:          Amusements/Games
URL:            https://github.com/
Source0:        %{name}-%{version}.tar.gz
BuildArch:      x86_64

BuildRequires:  gcc-c++
BuildRequires:  make
Requires:       alsa-utils
Requires:       hicolor-icon-theme

%description
Pixelblock is a collection of six small pixel games: falling blocks, brick
breaker, snake, racing, crate pushing and air fight. All six run inside a
single window with one launcher, keyboard controls and 8-bit sound.

%prep
%setup -q

%build
make %{?_smp_mflags}

%install
rm -rf %{buildroot}
make install DESTDIR=%{buildroot} PREFIX=%{_prefix}

%post
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q %{_datadir}/applications || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f %{_datadir}/icons/hicolor 2>/dev/null || true
fi

%postun
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q %{_datadir}/applications || true
fi

%files
%{_bindir}/pixelblock
%{_datadir}/applications/pixelblock.desktop
%{_datadir}/pixmaps/pixelblock.png
%{_datadir}/icons/hicolor/*/apps/pixelblock.png

%changelog
* Mon Dec 07 2026 Reuben <reuben@localhost> - 2.1.0-1
- Reworked racing with a ninth-place grid, upward traffic and NPC collision avoidance
* Mon Dec 07 2026 Reuben <reuben@localhost> - 2.0.1-1
- Fixed application-menu icon lookup and updated the airfight card palette
* Mon Dec 07 2026 Reuben <reuben@localhost> - 2.0.0-1
- Added Japanese pixel UI, Big Sur artwork and final aircraft palette
- Added all 108 Boxxle Sokoban levels and 12 Breakout stages
* Mon Dec 07 2026 Reuben <reuben@localhost> - 1.3.3-1
- Added all 108 Boxxle Sokoban levels and 12 Breakout stages with clear-completion screens
* Sun Dec 06 2026 Reuben <reuben@localhost> - 1.3.2-1
- Neutral branding, single-window collection, iOS and Android ports
