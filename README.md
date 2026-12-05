zathura - a document viewer
===========================

zathura is a highly customizable and functional document viewer based on the
girara user interface library and several document libraries.

読書ガイド付きの改造版 (reading-guide ブランチ)
----------------------------------------------

このブランチは、文書を開いたときに 1 文だけを緑でハイライトする「読書ガイド」
を本家の zathura に追加したものです。

| キー | 動作 |
|------|------|
| `)`  | 次の文へ (`5)` のように回数を指定できます) |
| `(`  | 前の文へ |
| `gs` | ハイライトの表示 / 非表示 |

`zathurarc` では `set reading-guide false` で起動時のハイライトを止め、
`set reading-guide-color "rgba(0,200,0,0.3)"` で色を変えられます。

### 他の PC に入れる手順 (macOS / Homebrew)

以下は 1 台の Mac で行った手順をまとめたもので、他の環境では未検証です。

1. 依存ライブラリを入れます。足りないものがあれば `meson setup` が名前を
   表示します。

       brew install meson ninja pkg-config gettext gtk4 girara json-glib libmagic sqlite xxhash poppler

2. この改造版の本体をビルドして入れます。

       git clone -b reading-guide https://github.com/y-muraka/zathura.git
       cd zathura
       meson setup build --prefix=$HOME/zathura-install -Dmanpages=disabled
       ninja -C build
       meson install -C build
       cd ..

3. PDF プラグインを、入れた本体に合わせてビルドして入れます。

       git clone https://github.com/pwmt/zathura-pdf-poppler.git
       cd zathura-pdf-poppler
       PKG_CONFIG_PATH=$HOME/zathura-install/lib/pkgconfig meson setup build --prefix=$HOME/zathura-install
       ninja -C build
       meson install -C build

4. コマンドとして使えるようにリンクを張ります。Homebrew 版の zathura が
   入っている場合は、先に `brew uninstall --ignore-dependencies zathura` で
   外してください (`sphinx-doc` などが自動で一緒に消えることがあります)。

       ln -s $HOME/zathura-install/bin/zathura /opt/homebrew/bin/zathura

`zathura --version` に `(plugin) pdf-poppler` の行が出れば成功です。

### Linux の場合

流れは同じで、手順 1 をディストリビューションのパッケージ (gtk4、girara、
poppler-glib などの開発用パッケージ) に置き換えます。

* girara は 2026.07.07 以上が必要です。パッケージの版が古い場合は girara も
  ソースから入れてください。
* 手順 3 の `lib/pkgconfig` は、環境によって `lib64/pkgconfig` や
  `lib/x86_64-linux-gnu/pkgconfig` になります。

### 設定と更新

* 色やキーを変えている場合は `~/.config/zathura/zathurarc` もコピーします。
* 改造が更新されたら、`zathura` ディレクトリで `git pull` し、
  `ninja -C build && meson install -C build` を実行します。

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
