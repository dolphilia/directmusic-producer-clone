# GUI-02 浮動PropertiesとProject再起動

2026-11-11 JST。DirectMusic Producer 5.3.0.900のSEG-10・SEG-13の原版観測（O）と、Apple M1 Pro・macOS 15.6.1のRelease（L）を照合した。入力は[GUI-01の合成Project](reconstruction-gui-baseline-2026-11-11.md)の作業コピー。[原版のProperties操作](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [原版の再起動記録](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md)

## 浮動Propertiesとフォーカス

Propertiesを本体ウィンドウに関連付けたJUCEの独立ウィンドウに移した。開閉でTimelineの幅は変わらない。位置・寸法と表示状態をUI設定へ保存する。macOS側では標準のタイトルバーとリサイズを使い、初期内容領域は410×382論理ptとした。文書行はSegment、Loop、Info、Boundaryの4タブ、TimelineのTimeSig選択はTimeSig Track Propertiesに接続した。F11とウィンドウの閉じる操作で編集へフォーカスを戻す。Propertiesにフォーカスがあるときの⌘Wも同じ動作。[ウィンドウとコマンドの実装](../../apps/desktop/src/Main.cpp) · [タブと入力欄](../../apps/desktop/src/editors/ProducerProperties.cpp)

- Segment1を編集中、浮動PropertiesのBoundaryを表示し、ツリーのSegment2を選択した。編集窓を追加せず、TransportとPropertiesの対象がSegment2に変わった。Segment2でBoundaryを表示してからSegment1に戻すと、そのタブを維持した。
- TimeSigを選んだTimelineを背後に残し、F11でPropertiesを閉じ、再度F11でTimeSig Track Propertiesが開くことを確認した。浮動ウィンドウをドラッグで移動し、⌘Wで編集窓を残して閉じた。
- Infoを開くとSubjectへフォーカスが移る。空白キーは入力欄に入り、Transportは停止を維持した。Escapeで未確定の入力が消え、Enterで確定した入力は文書のUndo／Redoに入った。最終Releaseでは浮動ウィンドウのSegmentタブにフォーカスを移し、その場で⌘Z／⌘⇧ZによりSubjectが戻ることを確認した。InfoのSubjectはMac側の既存のEnter確定を使う。
- 合成入力のSegment1のSubjectを `Floating Inspector` として保存した。独立したRIFF読み取りで、`UNFO/USBJ` の追加と、その他のSegment1チャンク、Project、Segment2のバイト一致を確認した。

## 別プロセス復元

通常起動は前回の保存済みProjectをUI設定から読む。自動復元ではルートを閉じ、エディターとPrimaryを選択していない状態から始める。浮動Propertiesを開いたまま終了した場合は、Project名とProject Fileを表示する。ファイル行のダブルクリックでエディターを開く。TimelineはProjectと文書のパスに結び付けて、左端、編集カーソル、ズーム、鍵盤の縦位置、Part、Snap、CCの表示を別設定から読む。文書選択、入力イベントの選択状態とPropertiesタブは起動時に作り直す。[Timelineの表示状態](../../apps/desktop/src/editors/Timeline.cpp) · [診断引数](building.md)

1. Releaseで `--ui-settings <View.settings> --open <Mac GUI Baseline.pro>`。Segment1のPart 2、Pitch Bend、左端30,720 ticks（第11小節）を選択し、Propertiesを表示したまま通常終了。
2. 同じ設定ファイルを指定し、Projectのパス指定を省いて別プロセスを起動した。Project Propertiesを確認し、移動後の保存ウィンドウ座標・寸法 `1162 245 410 382` が一致した。F11で閉じると、折りたたまれたProjectだけが表示され、エディターとPrimaryは空だった。
3. ルートを展開してSegment1.sgpをダブルクリックし、第11小節、Part 2、Pitch Bend、縦スクロール値43の復元を確認した。文書の無編集再保存前後で `.pro` と両 `.sgp` のSHA-256が一致した。MacのProjectツリーには子ファイルの書込情報の更新が残るため、子の再保存後にProjectの未保存印が付く。
4. Subjectの保存後、もう一度別プロセスでProjectとSegment1を開いた。第11小節、Part 2、Pitch Bend、および保存済みのSubjectを確認した。FileのClose Project後に通常終了し、同じ設定ファイルで再起動すると前回Projectは復元されなかった。

ReleaseとDebugのCTestは各125件、core ASan／UBSanのCTestは124件が成功した。設定、合成入力、ハッシュ、RIFFの検査、起動時PNG、テストログは `local/evidence/gui02-properties/` にある。起動時PNGは本体の内容領域、浮動ウィンドウとフォーカスはMacの実機操作で確認した。

## 残る照合

子窓の最小化・復元と子最大化時の操作、InfoのVersion／GUIDと参照整合性がGUI-02に残る。Project Propertiesの更新者などの追加項目と、SegmentのLength・Startの項目配置や入力は原版と差がある。Clock Time Loopと境界条件の残りはGUI-04で扱う。[照合計画](../plans/original-gui-fidelity-plan.md)
