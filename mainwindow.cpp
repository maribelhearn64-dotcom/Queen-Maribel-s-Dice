#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QMessageBox>
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->setWindowTitle("Queen Maribel's Dice v.1.0");
    initDiceButtons();
    diceValues.resize(6);
    isSelected.resize(6);
    currentMaxTurns = 3;          // ← 新增
    thisRollSelected.resize(6);   // ← 新增
    isSelected.fill(false);
    targetScore = 1000;
    turn = 0;                    // 确保从0开始
    totalScore = 0;
    currentState = ReadyToRoll;
    startNewTurn();              // ← 新增：调用新函数初始化第一轮
    ui->label_turn->setText(QString("Game turns:%1").arg(turn));
    ui->textBrowser_currScore->setText("0");
    ui->pushButton_hold->setEnabled(false);
    ui->pushButton_nextturn->setEnabled(false);
    ui->pushButton_rolldice->setEnabled(false);
    for(int i=0;i<6;i++){
        diceButtons[i]->setEnabled(false);
    }
//    ui->label_level->setPixmap(QPixmap(":/iconhere/db1.png")); 示例setpixmap用法
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::on_pushButton_rolldice_clicked()
{
    for(int i=0;i<6;i++){
            diceButtons[i]->setEnabled(true);
        }

        turn++;
        ui->comboBox->setEnabled(false);
        ui->label_turn->setText(QString("Game turns:%1").arg(turn));

        if(currentState == ReadyToRoll)
        {
            isSelected.fill(false);
            currentState = Choosing;
            ui->pushButton_rolldice->setEnabled(false);
        }

        // 投骰子...
        for(int i = 0; i < 6; i++)
        {
            if(!isSelected[i])
            {
                diceValues[i] = QRandomGenerator::global()->bounded(1, 7);
                QString path = QString(":/iconhere/db%1.png").arg(diceValues[i]);
                diceButtons[i]->setIcon(QIcon(path));
                diceButtons[i]->setIconSize(QSize(80, 80));
            }
        }

        ui->pushButton_hold->setEnabled(false);        // ← 新增：刚投完时禁用 Select
        ui->pushButton_nextturn->setEnabled(true);

        curvaTurn();
}

void MainWindow::on_pushButton_hold_clicked()
{
    int totalLocked = 0; // 记录目前桌面上总共被锁定了多少颗骰子

        // 1. 锁定已选中的骰子
        for(int i = 0; i < 6; i++)
        {
            if(isSelected[i])
            {
                diceButtons[i]->setEnabled(false);
                diceButtons[i]->setIcon(QIcon(":/iconhere/dx.png"));
                totalLocked++;
            }
        }

        // ================== 【修改后的阵型判断逻辑】 ==================
        int thisRollLockedCount = 0;
        int count[7] = {0}; // 统计本次选中的点数分布

        for(int i = 0; i < 6; i++)
        {
            if(thisRollSelected[i])
            {
                thisRollLockedCount++;
                count[diceValues[i]]++;
            }
        }

        bool isStrictHotDice = false;

        // 只有这一把（单次投掷）直接选中了6颗，才进行阵型判断
        if(thisRollLockedCount == 6)
        {
            bool isStraight = true;
            bool isSixOfAKind = false;

            // 检查顺子(1-6各一个) 和 六连(某个点数有6个)
            for(int i = 1; i <= 6; i++) {
                if(count[i] != 1) isStraight = false;
                if(count[i] == 6) isSixOfAKind = true;
            }

            if(isStraight || isSixOfAKind) {
                isStrictHotDice = true;
            }
        }

        // 逻辑分支 A：完美天胡 (顺子 / 六连) -> 触发重投奖励
        if(isStrictHotDice)
        {
            QMessageBox::information(this, "Hot Dice!", "PERFECT HOT DICE! YOU LUCKY LITTLE CUNT！");
            ui->label_meri->setPixmap(QPixmap(":/iconhere/merymaxscore.png"));
            ui->label_meri->setScaledContents(1);

            // 解锁所有骰子状态，准备全部重投
            isSelected.fill(false);
            thisRollSelected.fill(false);
            totalLocked = 0; // 骰子全解锁了，锁定数量归零
        }
        // 逻辑分支 B：普通的 6 颗满 -> 自动结算分数！
        else if (totalLocked == 6)
        {
            lockedTurnScore = currentTurnScore;
            endTurn(); // 直接结算进入下一回合
            return;    // 【关键】：直接结束函数，不再执行后面的重投逻辑，防止死局！
        }
        // ===============================================================

        // 2. 重投剩余骰子
        for(int i = 0; i < 6; i++)
        {
            if(!isSelected[i])
            {
                diceValues[i] = QRandomGenerator::global()->bounded(1, 7);
                QString path = QString(":/iconhere/db%1.png").arg(diceValues[i]);
                diceButtons[i]->setIcon(QIcon(path));
                diceButtons[i]->setIconSize(QSize(80, 80));

                // 确保重投的骰子恢复为可点击状态
                diceButtons[i]->setEnabled(true);
            }
        }

        // 3. 把当前的总分锁定下来
        lockedTurnScore = currentTurnScore;

        // 4. 重置本次选择记录
        thisRollSelected.fill(false);

        // 5. 校验新投出的骰子是不是死局
        curvaTurn();

        // 刚投完还没选任何骰子，禁用 Hold(重投) 按钮
        ui->pushButton_hold->setEnabled(false);
}


void MainWindow::on_pushButton_nextturn_clicked()
{//切换到下一回合
    endTurn();
}

void MainWindow::on_pushButton_exit_clicked()
{//new turn
    // 重新开始游戏 - 重置所有数据
        totalScore = 0;
        currentTurnScore = 0;
        turn = 0;
        currentState = ReadyToRoll;
        ui->label_meri->setPixmap(QPixmap(":/iconhere/merynormal.png"));
        ui->label_meri->setScaledContents(1);
        // roll可选
        ui->pushButton_rolldice->setEnabled(false);
        // 重置选中状态
        isSelected.fill(false);

        // 清空界面显示
        ui->label_total->setText("Total Score: 0");
        ui->textBrowser_currScore->setText("0");
        ui->label_turn->setText(QString("Game turns:%1").arg(turn));

        // 恢复所有按钮为可用状态
        ui->pushButton_rolldice->setEnabled(true);
        ui->pushButton_hold->setEnabled(false);
        ui->pushButton_nextturn->setEnabled(false);
        ui->comboBox->setEnabled(true);

        // 重置所有骰子按钮为初始图片
        for(int i = 0; i < 6; i++)
        {
            diceButtons[i]->setEnabled(true);
            diceButtons[i]->setStyleSheet("");           // 清除金边
            diceButtons[i]->setIcon(QIcon(":/iconhere/dbn.png"));  // 默认显示1点
            diceButtons[i]->setIconSize(QSize(80, 80));
            diceValues[i] = 1;   // 默认点数设为1
        }
}

void MainWindow::onDiceClicked(int index)
{
    //如果还没投骰子，点击骰子不会响应
    if (currentState == ReadyToRoll) {
            return;
        }
    isSelected[index] = !isSelected[index];
        thisRollSelected[index] = isSelected[index];

        // 更新图片
        if(isSelected[index])
            diceButtons[index]->setIcon(QIcon(QString(":/iconhere/dg%1.png").arg(diceValues[index])));
        else
            diceButtons[index]->setIcon(QIcon(QString(":/iconhere/db%1.png").arg(diceValues[index])));

        diceButtons[index]->style()->polish(diceButtons[index]);

        // 完整重新计算当前所有选中骰子的总分
        currentTurnScore = sumCurrentScore();
        ui->textBrowser_currScore->setText(QString::number(currentTurnScore));

        // ================== 【修改这里：去掉灰按钮限制】 ==================
        // 只要本次产生了大于 0 的新得分，Hold 按钮就允许点击！
        bool canHold = (currentTurnScore > lockedTurnScore);
        ui->pushButton_hold->setEnabled(canHold);
}

void MainWindow::initDiceButtons()
{
    diceButtons = {//6个数组存进一个容器
            ui->pushButton_d1, ui->pushButton_d2, ui->pushButton_d3,
            ui->pushButton_d4, ui->pushButton_d5, ui->pushButton_d6
        };
    for(int i = 0; i < 6; i++)
        {
            connect(diceButtons[i], &QPushButton::clicked,
                    this, [this, i](){ onDiceClicked(i); });
    }
}

int MainWindow::sumCurrentScore()
{//计算得分
    int thisScore = 0;
        int count[7] = {0};

        // 【关键修改】：只统计本次新选中的骰子 (thisRollSelected)
        for(int i = 0; i < 6; i++)
        {
            // 以前这里是 isSelected[i]，现在改成 thisRollSelected[i]
            if(thisRollSelected[i] && diceValues[i] >= 1 && diceValues[i] <= 6)
            {
                count[diceValues[i]]++;
            }
        }

        // 顺子
        bool hasStraight = true;
        for(int i = 1; i <= 6; i++)
        {
            if(count[i] == 0) hasStraight = false;
        }
        if(hasStraight)
            thisScore += 1500;

        // 处理1
        int ones = count[1];
        if(ones >= 3)
        {
            if(ones == 3)      thisScore += 1000;
            else if(ones == 4) thisScore += 2000;
            else if(ones == 5) thisScore += 3000;
            else if(ones == 6) thisScore += 4000;
        }
        else
        {
            thisScore += ones * 100;
        }

        // 处理非1点数
        for(int i = 2; i <= 6; i++)
        {
            int n = count[i];
            if(n == 0) continue;

            if(n >= 3)
            {
                if(n == 3)      thisScore += 300;
                else if(n == 4) thisScore += 200 * i;
                else if(n == 5) thisScore += 300 * i;
                else if(n == 6) thisScore += 400 * i;
            }
            else if(i == 5)
            {
                thisScore += n * 50;
            }
        }

        return lockedTurnScore + thisScore;
}

bool MainWindow::curvaTurn()
{
//    int count[7] = {0};
//        int remaining = 0;

//        // 统计未保留（刚投出的）骰子
//        for(int i = 0; i < 6; i++)
//        {
//            if(!isSelected[i] && diceValues[i] >= 1 && diceValues[i] <= 6)
//            {
//                count[diceValues[i]]++;
//                remaining++;
//            }
//        }

//        bool hasScore = (count[1] >= 1 || count[5] >= 1);
//        for(int i = 1; i <= 6; i++)
//        {
//            if(count[i] >= 3)
//            {
//                hasScore = true;
//                break;
//            }
//        }

//        // ==================== 第一次投掷（6个骰子） ====================
//        if(remaining == 6)
//        {
//            if(!hasScore)
//            {
//                // 只有不是最后一轮时，才弹窗吐槽
//                if(turn < currentMaxTurns)
//                {
//                    QMessageBox::information(this, "curva!", "curva！ a fuckin useless turn");
//                }

//                endTurn();                    // 结束本轮，最后一轮这里会直接进结算
//                return false;
//            }
//            return true;
//        }

//        // ==================== 第二次及以后投掷 ====================
//        if(!hasScore)
//        {
//            // 只有不是最后一轮时，才提示 next turn
////            if(turn < currentMaxTurns)
////            {
////                QMessageBox::information(this, "Farkle!", "next turn！");
////            }

//            endTurn();                        // 结束本轮，最后一轮这里会直接进结算
//            return false;
//        }

//        return true;   // 正常，继续让玩家选择
    int count[7] = {0};
        int remaining = 0;

        // 统计未保留（刚投出的）骰子
        for(int i = 0; i < 6; i++)
        {
            if(!isSelected[i] && diceValues[i] >= 1 && diceValues[i] <= 6)
            {
                count[diceValues[i]]++;
                remaining++;
            }
        }

        bool hasScore = (count[1] >= 1 || count[5] >= 1);
        for(int i = 1; i <= 6; i++)
        {
            if(count[i] >= 3)
            {
                hasScore = true;
                break;
            }
        }

        // ==================== 第一次投掷 或 全垒打后重投 ====================
        if(remaining == 6)
        {
            if(!hasScore)
            {
                if(turn < currentMaxTurns)
                {
                    ui->label_meri->setPixmap(QPixmap(":/iconhere/merycurva.png"));
                    ui->label_meri->setScaledContents(1);
                    QMessageBox::information(this, "curva!", "curva！ a fuckin useless turn\n");

                }

                // 【关键修改：爆点惩罚，分数清零】
                currentTurnScore = 0;

                endTurn();
                return false;
            }
            return true;
        }

        // ==================== 第二次及以后投掷 ====================
        if(!hasScore)
        {
            if(turn < currentMaxTurns)
            {
                ui->label_meri->setPixmap(QPixmap(":/iconhere/merycurva.png"));
                ui->label_meri->setScaledContents(1);
                QMessageBox::information(this, "Curva!", "you little greedy pussy！\nnext turn！");
            }

            // 【关键修改：爆点惩罚，分数清零】
            currentTurnScore = 0;

            endTurn();
            return false;
        }

        return true;   // 正常，继续让玩家选择
}

void MainWindow::startNewTurn()
{
    currentTurnScore = 0;
    lockedTurnScore = 0;
    isSelected.fill(false);
    thisRollSelected.fill(false);        // ← 新增：重置本轮选择
    currentState = ReadyToRoll;

    ui->pushButton_rolldice->setEnabled(true);
    ui->pushButton_hold->setEnabled(false);
    ui->pushButton_nextturn->setEnabled(false);

    for(int i = 0; i < 6; i++)
    {
        diceButtons[i]->setEnabled(true);
        diceButtons[i]->setIcon(QIcon(":/iconhere/dbn.png"));
        diceButtons[i]->setIconSize(QSize(80, 80));
    }

    ui->textBrowser_currScore->setText("0");
}

void MainWindow::endGame()
{
    currentState = GameOver;

    ui->pushButton_rolldice->setEnabled(false);
    ui->pushButton_hold->setEnabled(false);
    ui->pushButton_nextturn->setEnabled(false);
    ui->comboBox->setEnabled(false);

    ui->label_total->setText(QString("Total Score: %1").arg(totalScore));

    if(totalScore >= targetScore)
    {
        ui->label_meri->setPixmap(QPixmap(":/iconhere/meryhapp.png"));
        ui->label_meri->setScaledContents(1);
        QMessageBox::information(this, "🎉 win！",
            QString("congratulation！3 turns got %1 POINTS\ncaught the target %2 POINT!\n You are a wiener!").arg(totalScore).arg(targetScore));
    }
    else
    {
        ui->label_meri->setPixmap(QPixmap(":/iconhere/merycrycry.png"));
        ui->label_meri->setScaledContents(1);
        QMessageBox::information(this, "😢 curva,u failed!",
            QString("3 turns got %1 POINTS\ntarget %2 POINT，CURVA!!！").arg(totalScore).arg(targetScore));
    }
}

void MainWindow::endEXGame()
{
    currentState = GameOver;

        ui->pushButton_rolldice->setEnabled(false);
        ui->pushButton_hold->setEnabled(false);
        ui->pushButton_nextturn->setEnabled(false);
        ui->comboBox->setEnabled(false);

        // 更新最高分
        if(totalScore > highScore)
        {
            highScore = totalScore;
            ui->label_meri->setPixmap(QPixmap(":/iconhere/merymaxscore.png"));
            ui->label_meri->setScaledContents(1);
        }
        else{
            ui->label_meri->setPixmap(QPixmap(":/iconhere/meryhapp.png"));
            ui->label_meri->setScaledContents(1);
        }

        // 显示最终结果（10轮总分 + 最高分）
        QMessageBox::information(this, "🏆 EX mode FIN.",
            QString("10 turns over！\n\nsum scores：%1 POINTS\nHighest score：%2 POINTS")
                .arg(totalScore)
                .arg(highScore));
        ui->label_highest->setText(QString("EX mode\nHighest Score:%1").arg(highScore));
        // 可选：把最高分显示在界面上（如果你有 label_highScore 标签）
        // ui->label_highScore->setText(QString("High Score: %1").arg(highScore));
}

void MainWindow::endTurn()
{
    totalScore += currentTurnScore;
        ui->label_total->setText(QString("Total Score: %1").arg(totalScore));

        if(turn >= currentMaxTurns)          // 使用 currentMaxTurns 判断结束
        {
            if(currentMaxTurns == MAX_TURNS_EX)   // EX难度特殊处理
            {
                endEXGame();                      // 新增的EX结束函数
            }
            else
            {
                endGame();                        // 普通难度胜负判定
            }
        }
        else
        {
            if((currentMaxTurns == 3 &&turn == 2)||turn >= 8){
                ui->label_meri->setPixmap(QPixmap(":/iconhere/meryangry.png"));
                ui->label_meri->setScaledContents(1);
            }
            else{
                ui->label_meri->setPixmap(QPixmap(":/iconhere/merynormal.png"));
                ui->label_meri->setScaledContents(1);
            }
            startNewTurn();
        }
}

void MainWindow::on_comboBox_currentTextChanged(const QString &arg1)
{
    if(arg1 == "easy")
        {
            targetScore = 1000;
            currentMaxTurns = MAX_TURNS;
        }
        else if(arg1 == "normal")
        {
            targetScore = 1800;
            currentMaxTurns = MAX_TURNS;
        }
        else if(arg1 == "hard")
        {
            targetScore = 3000;
            currentMaxTurns = MAX_TURNS;
        }
        else if(arg1 == "lunatic")
        {
            targetScore = 7000;
            currentMaxTurns = MAX_TURNS;
        }
        else if(arg1 == "EX")
        {
            targetScore = 198964;
            currentMaxTurns = MAX_TURNS_EX;   // 10轮
        }
    ui->label_target->setText(QString("Target Score:%1").arg(targetScore));
}
