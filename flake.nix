{
  description = "Emoji selector plugin for Rofi";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    # Rofi is Linux-only.
    flake-utils.lib.eachSystem [ "x86_64-linux" "aarch64-linux" ] (
      system:
      let
        pkgs = import nixpkgs { inherit system; };
        inherit (pkgs) lib;

        # Keep the version in sync with configure.ac.
        version = builtins.head (
          builtins.match ".*AC_INIT\\(\\[rofi-emoji], \\[([^]]+)].*" (builtins.readFile ./configure.ac)
        );

        # Only include the files needed to build, so editing docs or
        # screenshots does not cause rebuilds, and generated autotools files
        # in the working tree never leak in.
        src = lib.fileset.toSource {
          root = ./.;
          fileset = lib.fileset.unions [
            ./configure.ac
            ./Makefile.am
            ./m4
            ./src
            ./tests
            ./all_emojis.txt
            ./clipboard-adapter.sh
            ./README.md
            ./LICENSE
          ];
        };

        clipboardAdapters = [
          pkgs.libnotify
          # Wayland
          pkgs.wl-clipboard
          pkgs.wtype
          # X11
          pkgs.xclip
          pkgs.xdotool
          pkgs.xsel
        ];

        rofi-emoji = pkgs.stdenv.mkDerivation {
          pname = "rofi-emoji";
          inherit version src;

          strictDeps = true;

          nativeBuildInputs = [
            pkgs.autoreconfHook
            pkgs.pkg-config
            pkgs.makeWrapper
          ];

          buildInputs = [
            pkgs.cairo
            pkgs.glib
            pkgs.libnotify
            pkgs.rofi-unwrapped
          ];

          checkInputs = [ pkgs.check ];
          configureFlags = [ "--with-check" ];
          doCheck = true;

          # configure.ac reads the plugin dir from rofi's pkg-config, which
          # points into rofi's own (read-only) store path.
          installFlags = [ "plugindir=${placeholder "out"}/lib/rofi" ];

          postPatch = ''
            patchShebangs clipboard-adapter.sh
          '';

          postFixup = ''
            chmod +x $out/share/rofi-emoji/clipboard-adapter.sh
            wrapProgram $out/share/rofi-emoji/clipboard-adapter.sh \
              --prefix PATH : ${lib.makeBinPath clipboardAdapters}
          '';

          meta = {
            description = "Emoji selector plugin for Rofi";
            homepage = "https://github.com/Mange/rofi-emoji";
            license = lib.licenses.mit;
            platforms = lib.platforms.linux;
          };
        };

        # Rofi with the locally built plugin, for trying out the result.
        rofi-with-emoji = pkgs.rofi.override { plugins = [ rofi-emoji ]; };
      in
      {
        packages = {
          default = rofi-emoji;
          inherit rofi-emoji rofi-with-emoji;
        };

        apps.default = {
          type = "app";
          program = "${pkgs.writeShellScript "rofi-emoji" ''
            exec ${rofi-with-emoji}/bin/rofi -modi emoji -show emoji "$@"
          ''}";
        };

        checks = {
          inherit rofi-emoji;
        };

        devShells.default = pkgs.mkShell {
          inputsFrom = [ rofi-emoji ];
          packages =
            with pkgs;
            [
              # Build tools used by run-development.sh
              autoconf
              automake
              libtool
              clang

              # Optional but useful dev tools
              clang-tools
              bear

              # Running the plugin locally
              rofi
            ]
            ++ clipboardAdapters;
        };

        formatter = pkgs.nixfmt;
      }
    );
}
