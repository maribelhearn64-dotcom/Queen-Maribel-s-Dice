#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QRandomGenerator>//生成随机数
#include <QPushButton>

QT_BEGIN_NAMESPACE
enum gameState{
    ReadyToRoll,        // 可以开始投掷（新回合）
    Choosing,           // 已投出，可选择保留骰子
    Deciding,           // 已选择，可继续投或Bank
    GameOver            // 达到目标分数或手动结束
};

namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_rolldice_clicked();

    void on_pushButton_hold_clicked();

    void on_pushButton_nextturn_clicked();

    void on_pushButton_exit_clicked();//new turn

    void onDiceClicked(int index);

    void on_comboBox_currentTextChanged(const QString &arg1);

private:
    Ui::MainWindow *ui;
    QVector<QPushButton*> diceButtons;   // 6个骰子按钮
    QVector<int> diceValues;             // 当前每个骰子的点数 (1-6)
    QVector<bool> isSelected;            // 该骰子是否被保留
    QVector<bool> thisRollSelected;   // 本轮新选中的骰子（用于计分）
    int totalScore = 0;                  // 总分
    int highScore = 0;                   // 历史最高分
    int currentTurnScore = 0;            // 本回合当前得分
    int turn = 0;
    int targetScore = 0;
    gameState currentState = ReadyToRoll;
    void initDiceButtons();
    int sumCurrentScore();//计算当前分数
    bool curvaTurn();
    const int MAX_TURNS = 3;   // ← 新增：固定3轮
    const int MAX_TURNS_EX = 10;
    int currentMaxTurns = 3;   // 当前难度对应的最大轮数（3 或 10）
    int lockedTurnScore;
    void startNewTurn();       // ← 新增
    void endGame();            // ← 新增：3轮结束后的胜负判定
    void endEXGame(); //ex难度结束条件
    void endTurn();
};

#endif // MAINWINDOW_H
