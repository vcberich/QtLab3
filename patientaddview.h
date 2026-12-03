#ifndef PATIENTADDVIEW_H
#define PATIENTADDVIEW_H

#include <QWidget>

namespace Ui {
class patientAddView;
}

class patientAddView : public QWidget
{
    Q_OBJECT

public:
    explicit patientAddView(QWidget *parent = nullptr);
    ~patientAddView();

private:
    Ui::patientAddView *ui;
};

#endif // PATIENTADDVIEW_H
