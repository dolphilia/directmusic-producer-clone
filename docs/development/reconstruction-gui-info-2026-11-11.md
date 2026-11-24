# GUI-02 Segment InfoのVersionとGUID

2026-11-11 JST。DirectMusic Producer 5.3.0.900のSEG-10（O）を、Apple M1 Pro・macOS 15.6.1のRelease（L）と照合した。原版の資料ではVersionの初期値は1.0.0.0。Edit GUIDのOKは生成前は無効で、Create New GUIDの後に有効になる。Cancel後の保存ファイルで元のGUIDを確認している。原版でGUID変更を確定した場合の参照更新は、この観測には含まれない。[原版のProperties操作](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [Infoの画像](../../legacy/windows/docs/analysis/original-gui/figures/props-12-info.jpg) · [GUID生成後の画像](../../legacy/windows/docs/analysis/original-gui/figures/props-14-guid-generated.jpg)

## 実装

- Subject、Author、Copyright、Version、Informationの順に並べ、Infoを開くとSubjectにフォーカスする。Versionは4つの16-bit欄で、入力範囲は各0〜65,535。新規Segmentは1.0.0.0。読み込んだ値と `vers` の拡張バイトを保持し、同値の入力は履歴に追加しない。InformationはReturnで改行し、⌘Returnで確定する。[InfoのUI](../../apps/desktop/src/editors/ProducerProperties.cpp) · [RIFF編集](../../modules/formats/src/segment_edit.cpp)
- Edit GUIDは現在値を読み取り専用で表示し、新しい値を生成してからOKで確定する。生成・取消しだけでは文書に触れない。確定時は同じProjectにある既知のSegmentリンクを更新する。Project File ID、`jzfr`、埋め込みコピーとそのコピーを指すローカル参照を保持する。GUIDのUndo／Redoと参照更新は1つの操作になり、参照元の別編集のUndo／Redoでも有効なGUIDを使う。Project外のファイルや未解決の文書は更新対象外。[Projectの履歴と参照更新](../../modules/project/src/session.cpp)
- GUID変更が未保存の文書で⌘Sを押すと、参照を含めてSave Projectを実行する。該当文書のSave AsはProject保存後に使える。保存時は全出力を一時ファイルに用意し、子文書から置き換える。途中でProjectを置換できない場合は子文書をバックアップから戻す。プロセス強制終了や電源断をまたぐ複数ファイルの原子性は未対応。[保存処理](../../modules/project/src/session.cpp)

## Releaseでの照合

1. 合成Project `Identity Proof.pro` は、2小節目でTargetをSecondary起動するCue、Targetへのリンクと埋め込みコピーを持つContainerの3文書。TargetのInfoで初期1.0.0.0を確認し、Versionの第2欄を42へ変更した。Undoで0、Redoで42へ戻り、Informationに2行を入れて保存した。
2. GUIDの生成後にCancelし、元の値を再表示した。再生成してOKを押し、文書のUndo／Redoで旧GUIDと新GUIDを確認した。⌘S後の独立RIFF検査で、Target、Projectの `filh`、CueのSegmentRef、Containerのリンク先GUIDが一致した。Versionは1.42.0.0、Containerの埋め込みGUIDは元の値だった。
3. 別プロセスで同じProjectを開き、TargetのVersion、Informationの2行、新しいGUIDを再表示した。Cueの再生では、元の音符が消音した区間を挟み、指定の3,072 ticks以降にSegmentRefが発音した。内蔵スピーカー向けの48 kHz Core Audio callbackで、3,211 ticksに子演奏1件、SegmentRefの起動脱落0件、ブロック最大振幅0.078760を観測した。Containerの `linked` からも `Audition: Alias: linked` を確認した。音響録音・聴取は未実施。

DebugとReleaseのCTestは各127件、core ASan／UBSanのCTestは126件が成功した。追加した検査では、VersionのWORD順序と未知バイト保持、GUID衝突時の無変更、参照元の履歴、埋め込みコピー、保存後のUndoを確認した。Projectの保存先をディレクトリにして公開段階を失敗させ、旧Projectと子ファイルの全バイトが戻ること、および再試行で開けることを照合した。合成入力、独立RIFF検査、CTestとcallbackのログは `local/evidence/gui02-info/` にある。[回帰試験](../../tests/core_tests.cpp)

次はSegmentタブのLengthダイアログとBar・Beat・Grid・TickのStart操作を原版と照合する。LoopとBoundaryの演奏条件はGUI-04に続く。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
