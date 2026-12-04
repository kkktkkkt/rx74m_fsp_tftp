#ifndef APP_FS_TEST_H
#define APP_FS_TEST_H

/* Phase 3 実機確認用。前回起動時の書込み内容の保持確認と、100KiB の書込み・読戻し検証を行う。fs_init 成功後に呼ぶ */
void fs_selftest(void);

#endif /* APP_FS_TEST_H */
