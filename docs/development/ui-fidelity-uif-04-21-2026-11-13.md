# UIF-04-21 再生中の切替先の選択とTransition

## 原版と比較条件

O。SEG-10の図4〜6を確認した。A-PrimaryをPlay From Startで再生すると、緑の再生ボタンが赤い停止ボタンに変わる。Project TreeのC-Pickupの論理ノードを1回クリックするとTransportはCを指し、Aの子窓と進む赤い位置線が残る。Transitionを左クリックして切り替えた後も、Aの子窓と切替位置付近の線が残る。図6にはTransitionの操作案内がある。原版の実行ログと音声収録はチェックアウトに含まれていない。[原版の操作と図4〜6](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#素材と共通操作) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-21/original.sha256)

L。UIF-04-20のA-PrimaryとC-Pickupの素材を使用した。両文書を開いてAの子窓を最大化し、1280×828 ptと900×828 pt、別起動で同じ操作を照合した。今回はUse Segment's Defaultをオン、BridgeとPatternをNoneとした。検証用SGPではAとCがともにImmediate／Quick Response。切替元と切替先の保存済み境界を入れ替える試験は図7以降で扱う。[素材と設定](ui-fidelity-uif-04-20-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-21/input.sha256)

## 実装と照合

L。修正前もCを単クリックするとTransportはC、子窓はA、再生と位置線はAのまま進んだ。切替後はAの位置線が先頭に戻った。修正後は音声側が切替を実行した瞬間のAのtickを、切替の状態と一緒に通知する。TransportのTransitionから切り替えたときに、そのtickをAの赤い線として表示する。I。即時停止後も表示を残し、新たな先頭再生、位置追従の解除、Aの編集カーソルの変更、Projectの切替で解除する。ポインターがTransition上にあるときはStatus Barに操作案内を表示する。[音声側の実装](../../modules/engine/src/renderer.cpp) · [画面側の実装](../../apps/desktop/src/Main.cpp) · [修正前後の位置線](../../local/evidence/ui-fidelity/UIF-04-21/playhead-comparison.png)

3試行とも、先頭再生で2つの赤い停止アイコンが現れ、Cを1回クリックするとTransportだけがCになった。AのOrgan 1と赤い線は表示されたまま進み、Transitionの左クリックでCが同じ再生回に入った。切替後もAの表示を保ち、通常幅の赤い線は画像上でx=644→718→862 pxと進み、切替後の2枚と即時停止後はx=862 pxに残った。900 ptではx=622→680→794 pxで、切替後はx=794 px。別起動では停止後にAのルーラーをクリックすると編集カーソルに切り替わった。通常幅と狭幅でPROとSGPを変更せず、別起動でも入力と全バイト一致した。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-21/screen-comparison.png) · [狭幅の切替後](../../local/evidence/ui-fidelity/UIF-04-21/narrow-switched.jpg) · [別起動のルーラー操作後](../../local/evidence/ui-fidelity/UIF-04-21/reopen-edit-cursor.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-21/accessibility.json)

48 kHzのCore Audio callbackでは、Aの切替位置が通常幅5095 ticks、狭幅と別起動5030 ticks。いずれも画面の位置線と一致し、AからCへの切替で再生回は変わらず、CのOffsetは進んだ。Cの本体区間で非ゼロフレームが増え、Stop Immediately後はピーク0。Bridge経由でも元の位置を保持することを既存の境界試験に追加して確認した。今回は切替時刻を揃えた発音比較、実音の録音・聴取、物理MIDIは未実施。[画素とcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-21/verification.json) · [通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-21/main-series.jsonl) · [回帰試験](../../tests/transport_tests.cpp)

図4〜6の選択・切替操作と元の位置線の保持を修正して受入。MacのStatus Barは通常時に再生中の文書名を表示し、切替後のOffsetはCの時刻。原版の図6の操作案内はMacの比較画像に採取できていない。次は図7・8で、AがBarline、CがImmediateのときの境界と発音を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-21/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-21/ctest-asan.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-04-21/release.sha256)
