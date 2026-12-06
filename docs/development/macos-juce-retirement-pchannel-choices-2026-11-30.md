# ToolGraph・Band・MuteのPChannel一覧

2026-11-30。PChannel一覧の行、空白、ベベル、選択背景、フォーカス点線を、標準Reskia Releaseの専用 `NSView` へ移した。表示範囲は一覧のビューポートから求め、表示行だけをクリップして描く。アプリの既存コマンド、JUCEの入力とAX、数値欄、ボタン、スクロールバーは引き継ぐ。Add Next 16とHome／Endで範囲が変わっても行とクリック位置を同期させる。先行試作の `PRODUCER_NATIVE_CHOICE_LISTS` への依存は、この一覧から外した。[一覧の入力と提示](../../apps/desktop/src/editors/PChannelListDialog.h) · [一覧の共用描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp) · [先行する一覧の試作](macos-juce-retirement-common-controls-2026-11-30.md)

## 候補と起動

先行候補は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作 `b376b164…` で、行が空のとき背景まで空になる差を確認した。背景の寸法を行の高さからビューポートの表示可能寸法へ切り替えた。照合候補は `2a92de878c3340fa5515ce95ebb3daf5b7d752aeb63da50452ad6e031f22d40e`。ad hoc署名arm64 ZIPは `dbfe4e213d42102e179e33f126499d1b5e42427b6f7f2fe07d6eb3949a4d421e`。空の場所へ展開した候補で署名、固定版Reskia `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`、標準Releaseの全160 CTestを照合した。

先行・試作とも作業コピーを別に用意し、AppKit窓・外枠とReskia部品・エディターを有効にした。Core Audioの機器列挙が応答を返さないため、GUI操作とオフライン書き出しは機器照会を省く診断ライブラリを両候補に適用した。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。試作と最終候補は `pchannel-list-standard/` と `pchannel-list-visible-area/`、ToolGraphの操作と証拠は `document-info-tests/pchannel-accept.zsh` と各 `*toolgraph-pchannel-*/`、BandとMuteは `pchannel-shared-tests/` に保管した。

## ToolGraph

英語1280 pt・2×で `Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）のTreeから `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）を開いた。入力設定は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`。残り3ファイルの入力ハッシュは各 `input.sha256` に記録した。

1. Insert PChannel Groupを開き、空一覧と白い背景を確認する。Add Next 16で2〜17を追加する。途中の行をクリックし、Home／Endで上下端まで移動する。
2. 数値欄へ既に割当済みの1を入力し、AddとAdd Next 16が無効になることを確認する。Escで戻り、Project一式のハッシュを照合する。
3. 再表示して2〜17を確定する。Undo／Redo、保存、別プロセスで同じ範囲を照合する。先行と試作のTGPは全バイト一致し、SHA-256は `93810017a58f3523da4c0b35f81cbea8392a358d844d6302bdd54126ac318f7f`。

RIFFの独立読取では `LIST mpcg` に1と2〜17の2グループが保存され、既存のToolと割当を含む他のチャンクは全バイト一致した。先行と試作で行とボタンのAX座標が一致した。初期の空一覧66,912画素とスクロールバーは全画素一致した。Home後の同じ測定域で1,767画素、End後は2,278画素に差があり、サンプル行の字形幅はHome後42→43 px、End後44→44 px。画素の証拠は `pchannel-shared-tests/toolgraph-visible-pixels.json`。

`--snapshot-pchannel-choices` がAppKitコンテンツから採取した診断PNGは896×398 px、`fa47a4d8540470b52b8c458b0085d46444ebfa35aed86866a8cf14f840f5bf4b`。 `PRODUCER_PCHANNEL_SURFACE_FAILURE=initial` で状態表示 `03de971dc4bef15d52fddfbae58f3742df205018e5e3c9b41f869e35b1aabffa` を採取し、復旧後に編集・保存したTGPは通常の保存と全バイト一致した。証拠は `candidate-en-toolgraph-pchannel-visible/` と `candidate-en-toolgraph-pchannel-visible-failure/`。

## BandとMuteの共用経路

- Bandは日本語900 pt・2×。`BandProject.pro`（`b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`）のTreeで `Standalone Band.bnp`（`63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42`）を開いた。Add/Remove PChannelsに17を入力して追加し、選択、Esc、再表示で17が消えることを比較した。確定・保存し、別起動で一覧を開いてEndを押し、17を表示した。先行と試作の保存BNPは `baf2e7059ad5cf30e126acd4d480eb46d45bd3db25fc9860ae860bd6f13afe50`。試作の選択中PNGは `64f5f9e4e1c7d1b27ef4eef86d025b243bfbabb9e48a5cf80daa0a53825a1778`。入力設定は `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。
- Muteは英語1280 pt・2×。`Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）の `Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）でMuteのセルを右クリックし、Add/Remove PChannelsを選んだ。Bandと同じ17の追加・取消し・保存を照合し、別プロセスで一覧の末尾へ移動して17を表示した。先行と試作の保存SGPは `6b7517db265bba1caab8f3df3d7cf3ccb10fc22f3b4dfe1ecae2b53220a6ed10`。試作の選択中PNGは `b9a69e6453ccf9e907b794e22e7f313c0c74c66a8ea1339a83071bb1671783ca`。入力設定は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。

両試験で取消しの前後にProjectを構成する入力ファイルが一致した。先行と試作の編集前後で48 kHzの範囲WAVを比較し、各素材につき4本が全バイト一致した。

| 素材と範囲 | フレーム数 | WAVのSHA-256 |
| --- | ---: | --- |
| ToolGraph 0〜3072 tick | 96,000 | `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e` |
| Band 0〜6144 tick | 192,000 | `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100` |
| Mute 0〜11,520 tick | 360,000 | `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9` |

各WAVで非無音のサンプルを確認した。独立した保存値とWAVの証拠は `pchannel-shared-tests/toolgraph-riff.json` と `wav/comparison.json`。

## 部品の範囲

PChannel一覧の旧描画名 `PChannel choice rows` と `Choice list frames and focus` は標準の専用面から外した。コンパクトスクロールバーのトラックとつまみ、他の共通部品とモーダル入力ホストは後続で移す。通常のCore Audioでの再生と、倍率の異なる物理画面間の移動は最終候補の再試験へ引き継ぐ。
