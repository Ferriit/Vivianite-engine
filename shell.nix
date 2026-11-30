{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  packages = [
    pkgs.cmake
    pkgs.ninja
    pkgs.pkg-config
    pkgs.gcc
    pkgs.gdb

    pkgs.libffi
    pkgs.glew
    pkgs.libGL
    pkgs.gtkmm4
    pkgs.openal

    pkgs.mesa-demos

    # X11 core
    pkgs.xorg.libX11
    pkgs.xorg.libXext

    # X11 extensions
    pkgs.xorg.libXrandr
    pkgs.xorg.libXinerama
    pkgs.xorg.libXcursor
    pkgs.xorg.libXi
    pkgs.xorg.libXxf86vm
    pkgs.xorg.libXrender
    pkgs.xorg.libXfixes
    pkgs.xorg.libXScrnSaver
    pkgs.xorg.libXtst

    # Other X11 dependencies
    pkgs.xorg.libXcomposite
    pkgs.xorg.libXdamage
    pkgs.xorg.libXau
    pkgs.xorg.libxcb

    pkgs.wayland
    pkgs.wayland-scanner
    pkgs.libxkbcommon
  ];

  shellHook = ''
    set +e

    if [ ! -d .venv ]; then
      python -m venv .venv || exit 0
    fi

    export VIRTUAL_ENV_DISABLE_PROMPT=1
    . .venv/bin/activate

    python -m pip install -U pip setuptools wheel
    python -m pip install "glad2==2.0.8" || true

    echo "shellHook done."
  '';
}
