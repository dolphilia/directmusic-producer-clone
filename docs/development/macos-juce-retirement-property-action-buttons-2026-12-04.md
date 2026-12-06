# Container・時刻イベント・Velocity曲線のPropertiesボタン

標準の共用Propertiesで、ContainerのAdd/Remove Files、時刻イベントの編集ボタン、Velocity曲線のFlip VerticalとFlip HorizontalをReskiaの共用ボタンへ移した。行の配置、通常・無効・押下、入力とアクセシビリティは既存のボタンの状態を使う。比較版は従来の描画を保持する。[Propertiesのボタン](../../apps/desktop/src/editors/ProducerProperties.h) · [共用描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名済みarm64展開候補 `ee767f9ea2fa0051ced71f2762150439b446443178209a5893f80d051bddd60a`。ZIPは `d1418ad0c67dfb0628dc47e1b7f13c1782e28072caeee8a6c9c43314286eb088`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件、標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-property-action-buttons-signed.wLMEld/) · [外付け保管台帳](../../local/external-storage/juce-retirement-property-action-buttons-2026-12-04.tsv)

英語2×のSegment LinksからAdd/Remove Filesを開き、並び順・取消し・素材のハッシュ一致を照合した。試験注入したボタン面の初回描画失敗から復旧した。同じ入口で先行のログにあったJUCEのボタン面・ラベル描画は候補で0件だった。Script Contentからの同じダイアログ、埋め込みContainerの別起動とAliasの保存・履歴を照合し、別起動でも同ログは0件だった。[Containerの操作と別起動](../../local/juce-retirement-dec01/appkit-property-action-buttons-proof.J0w6em/)

英語2×のVelocity曲線は横反転で `0.25000→0.75000` が `0.75000→0.25000` になった。縦反転で元の端点に戻り、各保存とUndo／RedoのSGPは先行と全バイト一致した。横反転のSHA-256は `10656003611e3473a595277f9a309d678aaafadcc8d945bda7152c188f823fea`。時刻イベントはTimelineから英語のSegment Triggerと日本語のScript Routineを開き、確定・取消し・Undo／Redoを別々に確認した。[Velocity反転](../../local/juce-retirement-dec01/appkit-property-action-buttons-proof.J0w6em/candidate-velocity-saved-en2/) · [Segment Trigger](../../local/juce-retirement-dec01/appkit-property-action-buttons-proof.J0w6em/candidate-timed-trigger-en2/) · [Script Routine](../../local/juce-retirement-dec01/appkit-property-action-buttons-proof.J0w6em/candidate-timed-script-ja1-verified/)
