zathura - 読書ガイド付きの改造版
================================

[English](README.md) | 日本語

このリポジトリは、文書を開いたときに 1 文だけを緑でハイライトする「読書ガイド」
を本家の [zathura](https://github.com/pwmt/zathura) に追加したものです
(`reading-guide` ブランチ)。

![1 文ずつ緑のハイライトが進んでいく zathura の画面](doc/images/reading-guide-ja.gif)

使い方
------

| キー | 動作 |
|------|------|
| `)`  | 次の文へ (`5)` のように回数を指定できます) |
| `(`  | 前の文へ |
| `gs` | ハイライトの表示 / 非表示 |

`zathurarc` では `set reading-guide false` で起動時のハイライトを止め、
`set reading-guide-color "rgba(0,200,0,0.3)"` で色を変えられます。

文はページの文字の配置から取り出されます。ピリオド・疑問符・感嘆符、
`。！？．`、空行、行間の広がり、文字の大きさの変化で文が区切られます。

インストール (macOS / Homebrew)
-------------------------------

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

インストール (Linux / Ubuntu・Debian)
------------------------------------

以下は Ubuntu 26.04 の 1 台で行った手順をまとめたもので、他の環境では未検証です。
他のディストリビューションでは、手順 1 を対応する開発用パッケージに置き換えます。

1. 依存ライブラリを入れます。足りないものがあれば `meson setup` が名前を
   表示します。PDF プラグインには `libpoppler-glib-dev` が必要です
   (`libpoppler-dev` だけでは足りません)。

       sudo apt install git meson ninja-build pkg-config gettext libgtk-4-dev libjson-glib-dev libmagic-dev libsqlite3-dev libxxhash-dev libpoppler-glib-dev

2. girara をソースからビルドして入れます。この改造版には girara 2026.07.07
   以上が必要で、Ubuntu の `libgirara-dev` はそれより古いためです。

       git clone https://github.com/pwmt/girara.git
       cd girara
       meson setup build --prefix=$HOME/zathura-install
       ninja -C build
       meson install -C build
       cd ..

3. 入れた girara を `pkg-config` が見つけられるようにします。手順 4・5 と
   同じ端末で実行してください。これがないと `meson setup` がシステムの古い
   girara を見つけて `Invalid version, need 'girara' ['>=2026.07.07']` で
   止まります。

       export PKG_CONFIG_PATH=$HOME/zathura-install/lib/x86_64-linux-gnu/pkgconfig

   ディストリビューションによっては `lib64/pkgconfig` や `lib/pkgconfig` に
   なります。場所は `find ~/zathura-install -name girara.pc` で確認できます。

4. この改造版の本体をビルドして入れます。`-Dshell-completions=disabled` を
   付けないと、補完ファイルを `/usr/share` に入れようとして権限エラーで
   止まります。

       git clone -b reading-guide https://github.com/y-muraka/zathura.git
       cd zathura
       meson setup build --prefix=$HOME/zathura-install -Dmanpages=disabled -Dshell-completions=disabled
       ninja -C build
       meson install -C build
       cd ..

5. PDF プラグインを、入れた本体に合わせてビルドして入れます。

       git clone https://github.com/pwmt/zathura-pdf-poppler.git
       cd zathura-pdf-poppler
       meson setup build --prefix=$HOME/zathura-install
       ninja -C build
       meson install -C build

6. zathura は実行時に `~/zathura-install` の girara を使うので、
   `~/.bashrc` にエイリアスを追加し、新しい端末を開きます
   (または `source ~/.bashrc` を実行します)。

       alias zathura='LD_LIBRARY_PATH=$HOME/zathura-install/lib/x86_64-linux-gnu ~/zathura-install/bin/zathura'

   エイリアスが効くのは端末で `zathura` と打ったときだけです。
   ファイルマネージャーからは、入っていればシステムの zathura が開きます。

`zathura --version` に `(plugin) pdf-poppler` の行が出れば成功です。

### 設定と更新

* 色やキーを変えている場合は `~/.config/zathura/zathurarc` もコピーします。
* 改造が更新されたら、`zathura` ディレクトリで `git pull` し、
  `ninja -C build && meson install -C build` を実行します。

zathura 本体について
--------------------

必要なライブラリの一覧や通常のビルド方法など、zathura 本体の説明は
[README.md](README.md) の後半 (英語) を見てください。本体の不具合は
https://github.com/pwmt/zathura に報告してください。
