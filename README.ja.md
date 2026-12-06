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

他の PC に入れる手順 (macOS / Homebrew)
---------------------------------------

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

zathura 本体について
--------------------

必要なライブラリの一覧や通常のビルド方法など、zathura 本体の説明は
[README.md](README.md) の後半 (英語) を見てください。本体の不具合は
https://github.com/pwmt/zathura に報告してください。
