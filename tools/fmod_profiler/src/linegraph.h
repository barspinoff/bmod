#ifndef LINEGRAPH_H
#define LINEGRAPH_H

#include "helpers.h"
#include <QColor>
#include <QList>
#include <QObject>
#include <QPainter>
#include <QPaintEvent>
#include <QSize>
#include <QString>
#include <QWidget>

static const int MAX_NUM_VALUES = 50;

class LineValues : public QObject
{
    Q_OBJECT

  private:

    QList<float>  mValues;
    QString       mName;
    QPen          mLinePen;
    bool          mActive;
    float         mMaxValue;

    void recalculateMaximum(float inValue, float outValue);

  public:

    LineValues           ();
    ~LineValues          ();

    QString  getName     ();
    void     setName     (QString name);
    QColor   getColor    ();
    void     setColor    (QColor color);
    bool     getActive   ();
    void     setActive   (bool active);
    float    getMaximum  ();
    void     addValue    (float value);
    void     paint       (QPainter &painter);

  signals:

    void dataChanged();
};


class LineValuesGroup : public QObject
{
    Q_OBJECT

  private:

    QList<LineValues*>  mLines;
    QString             mName;
    QString             mDisplayUnit;
    int                 mDisplayPrecision;
    float               mMaxValue;
    bool                mMaxValueSliding;

    void recalculateMaximum();

  public:

    LineValuesGroup                   ();
    ~LineValuesGroup                  ();
    
    QString      getName              ();
    void         setName              (QString name);
    QString      getDisplayUnit       ();
    void         setDisplayUnit       (QString displayUnit);
    int          getDisplayPrecision  ();
    void         setDisplayPrecision  (int displayPrecision);
    float        getMaximum           ();
    void         setMaximum           (float value);
    bool         getMaximumSliding    ();
    void         setMaximumSliding    (bool sliding);
    LineValues*  addLine              (QString name, QColor color);
    void         paint                (QPainter &painter, QSize size);

  private slots:

    void slotLineDataChanged();

  signals:

    void dataChanged();
};


class LineGraph : public QWidget
{
    Q_OBJECT

  private:
    
    QList<LineValuesGroup*>   mGroups;
    ProfilerSimpleLabel      *mMaximumsLabel;
    ProfilerSimpleLabel      *mMinimumsLabel;
    QVBoxLayout              *mValueRangeLayout;
    ProfilerPixmapButton     *mGraphControlButton;
    QVBoxLayout              *mOptionsLayout;
    QHBoxLayout              *mWidgetLayout;
    
    // Base class functions
    void paintEvent(QPaintEvent *e);

    // Custom functions
    void updateMinMaxLabels();
    
  public:

    LineGraph                          (QWidget *parent = NULL, Qt::WindowFlags flags = 0);
    ~LineGraph                         ();

    // Base class functions
    const QSize       sizeHint         ();
    const QSize       minimumSizeHint  ();

    // Custom functions
    LineValuesGroup*  addGroup         (QString name, QString displayUnit, int displayPrecision);

  private slots:

    void slotOptionsClicked();
    void slotGroupDataChanged();

  signals:

    void optionsClicked();
};

#endif // LINEGRAPH_H
