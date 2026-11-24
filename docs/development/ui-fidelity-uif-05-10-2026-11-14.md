# UIF-05-10 Roomから空のChoose DLS Instrumentを開いて取り消す

## 原版の観測

O。DirectMusic Producer 5.3.0.900の2枚を目視した。Roomの楽器メニューからOther DLS...を選ぶと、363×281 pxのChoose DLS Instrumentが開く。上段はDLS Collectionsのコンボボックス、中央は白地のInstruments一覧。どちらも空で、下段はBank Hi 0、Bank Lo 0、Patch 8、OK、Cancelの横並び。Cancel後のPropertiesにはPChannel 10、Room、`GM (0, 0, 8)`、InstrumentとTransposeのチェックが残る。静止画と本文からは原版の空状態でのOKやEscの動作までは分からない。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#pchannel-210ドラムキットと-dls) · [空のダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/timed-85-choose-dls-empty.jpg) · [取消し後](../../legacy/windows/docs/analysis/original-gui/figures/timed-86-dls-cancel-room.jpg)

## macOS Release版の修正と照合

L。UIF-05-09のRoomを保存したBand StudyとSegment1を3組に複製した。macOS 15.6.1、Retina 2×、Band0を最大化。修正前も空の候補と0／0／8、Cancel後のRoomを確認した。Instrumentsはコンボボックスで、数値欄は縦並びだった。[修正前](../../local/evidence/ui-fidelity/UIF-05-10/baseline-empty.jpg)

原版の配置に沿って363×281 ptのダイアログにし、Instrumentsを常時見える一覧に変更した。Bank Hi・Bank Lo・Patchは下段に並び、アクセシビリティでも各項目の名前と値を読める。空のコレクションではOKを無効にし、Cancelに初期フォーカスを置く。コレクションに音色があれば先頭を初期選択し、選択した音色のバンクとパッチを表示する。確定は既存のDLS割当処理を使う。[実装](../../apps/desktop/src/Main.cpp) · [1280 ptの空状態](../../local/evidence/ui-fidelity/UIF-05-10/main-empty.jpg) · [900 ptの空状態](../../local/evidence/ui-fidelity/UIF-05-10/narrow-empty.jpg)

1280／900 ptで、RoomのボタンからOther DLS...を実行し、空のコレクションと一覧、0／0／8、OK無効を確認した。両幅のCancelに加え、1280 ptでEsc、900 ptでタイトルバーの閉じるボタンでもRoomのPropertiesに戻った。保存後はSGPとPROが3組とも入力と全バイト一致した。PChannel 1のOrgan 1とPan／Vol 92、PChannel 2の未割当、PChannel 10のRoomと移調0、Bandの論理2304・実2303 ticksを独立照合した。[取消し後のProperties](../../local/evidence/ui-fidelity/UIF-05-10/main-cancel.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-10/ax.json) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-10/verification.json)

DLSのある回帰用Projectでは、BandのAssign DLSとPropertiesのOther DLS...からScene PCMのScene Sourceが選択され、0／0／0とOK有効を確認した。試験用コピーで一時的にOrgan 1に切り替え、OKで `DLS (0, 0, 0)` を割り当てた。2回のUndoで元の割当に戻り、回帰用7ファイルのSHA-256は一致した。Release CTestは145件成功。[DLSがある一覧](../../local/evidence/ui-fidelity/UIF-05-10/populated-selection.jpg) · [適用結果](../../local/evidence/ui-fidelity/UIF-05-10/populated-applied.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-10/ctest-release.log)

空のダイアログの配置、読み取り値、取消し、保存の一致を修正して受入。Macではネイティブタイトルバーを使い、コレクションが空のときはコンボボックスを無効にする。原版で空のコンボボックスを展開できるかは未観測。試聴と再生は今回の照合に含めていない。
