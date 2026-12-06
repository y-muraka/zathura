zathura - a document viewer
===========================

zathura is a highly customizable and functional document viewer based on the
girara user interface library and several document libraries.

Reading guide fork (reading-guide branch)
-----------------------------------------

English | [日本語](README.ja.md)

This fork adds a *reading guide* to zathura: when a document is opened, one
sentence is highlighted in green to make the text easier to follow.

![zathura highlighting one sentence in green and moving on sentence by sentence](doc/images/reading-guide-en.gif)

| Key  | Action |
|------|--------|
| `)`  | Next sentence (takes a count, e.g. `5)`) |
| `(`  | Previous sentence |
| `gs` | Show / hide the highlight |

In `zathurarc`, `set reading-guide false` turns off the highlight on opening,
and `set reading-guide-color "rgba(0,200,0,0.3)"` changes its color.

Sentences are taken from the text layout of the page. They end at full stops,
question and exclamation marks, at `。！？．`, at empty lines, at larger line
distances and where the size of the text changes.

### Installing on another machine (macOS / Homebrew)

These steps were collected on one Mac and have not been tested elsewhere.

1. Install the dependencies. If something is missing, `meson setup` names it.

       brew install meson ninja pkg-config gettext gtk4 girara json-glib libmagic sqlite xxhash poppler

2. Build and install this fork.

       git clone -b reading-guide https://github.com/y-muraka/zathura.git
       cd zathura
       meson setup build --prefix=$HOME/zathura-install -Dmanpages=disabled
       ninja -C build
       meson install -C build
       cd ..

3. Build and install the PDF plugin against the installed zathura.

       git clone https://github.com/pwmt/zathura-pdf-poppler.git
       cd zathura-pdf-poppler
       PKG_CONFIG_PATH=$HOME/zathura-install/lib/pkgconfig meson setup build --prefix=$HOME/zathura-install
       ninja -C build
       meson install -C build

4. Link the command into your `PATH`. If zathura from Homebrew is installed,
   remove it first with `brew uninstall --ignore-dependencies zathura` (this
   can also remove packages such as `sphinx-doc` that were pulled in with it).

       ln -s $HOME/zathura-install/bin/zathura /opt/homebrew/bin/zathura

The installation worked if `zathura --version` lists `(plugin) pdf-poppler`.

### Linux

The steps are the same, with step 1 replaced by your distribution's
development packages (gtk4, girara, poppler-glib and so on).

* girara 2026.07.07 or later is required. If your distribution ships an older
  version, install girara from source as well.
* Depending on the system, `lib/pkgconfig` in step 3 is `lib64/pkgconfig` or
  `lib/x86_64-linux-gnu/pkgconfig`.

### Configuration and updates

* If you changed colors or keys, copy `~/.config/zathura/zathurarc` as well.
* To update, run `git pull` in the `zathura` directory, then
  `ninja -C build && meson install -C build`.

Requirements
------------

The following dependencies are required:

* `gtk4` (>= 4.18)
* `glib` (>= 2.84)
* `girara` (>= 2026.07.07)
* `libmagic` from file(1): for mime-type detection
* `json-glib`
* `sqlite3` (>= 3.25.0): sqlite3 database backend
* `libxxhash`: file hashing

The following dependencies are optional:
* `libsynctex` from TeXLive (>= 2): SyncTeX support
* `libseccomp`: sandbox support

For building zathura, the following dependencies are also required:

* `meson` (>= 1.5)
* `gettext`
* `pkgconf`

The following dependencies are optional build-time only dependencies:

* `librvsg-bin`: PNG icons
* `Sphinx`: manpages and HTML documentation
* `doxygen`: HTML documentation
* `breathe`: for HTML documentation
* `sphinx_rtd_theme`: for HTML documentation

Note that `Sphinx` is needed to build the manpages. If it is not installed, the
man pages won't be built. For building the HTML documentation, `doxygen`,
`breathe` and `sphinx_rtd_theme` are needed in addition to `Sphinx`.

The use of `libseccomp` and/or `landlock` to create a sandboxed environment is
optional and can be disabled by configure the build system with
`-Dseccomp=disabled` and `-Dlandlock=disabled`. The sandboxed version of zathura
will be built into a separate binary named `zathura-sandbox`.  Strict sandbox
mode will reduce the available functionality of zathura and provide a read only
document viewer.

Installation
------------

To build and install zathura using meson's ninja backend:

    meson build
    cd build
    ninja
    ninja install

> **Note:** The default backend for meson might vary based on the platform. Please
refer to the meson documentation for platform specific dependencies.

Bugs
----

Please report bugs at https://github.com/pwmt/zathura.
