#include "linegraph.h"
#include <QMap>
#include <QPalette>

//////////////////////////////////////////////////////////////////////////////
// LineGraph
//////////////////////////////////////////////////////////////////////////////
LineGraph::LineGraph(QWidget *parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    QMap<int, QString>  resources;
    QPalette            backPalette;

    mMaximumsLabel       = new ProfilerSimpleLabel();
    mMinimumsLabel       = new ProfilerSimpleLabel();
    mValueRangeLayout    = new QVBoxLayout();
    mGraphControlButton  = new ProfilerPixmapButton();
    mOptionsLayout       = new QVBoxLayout();
    mWidgetLayout        = new QHBoxLayout();

    connect(mGraphControlButton, SIGNAL(clicked()), this, SLOT(slotOptionsClicked()));

    mMaximumsLabel->setColor(Qt::white);

    mMinimumsLabel->setColor(Qt::white);

    mValueRangeLayout->addWidget(mMaximumsLabel);
    mValueRangeLayout->addStretch();
    mValueRangeLayout->addWidget(mMinimumsLabel);
    mValueRangeLayout->setContentsMargins(3, 1, 3, 1);

    resources.insert(ProfilerPixmapButton::Default, ":/Profiler/icon-options-up.png");
    resources.insert(ProfilerPixmapButton::Down, ":/Profiler/icon-options-down.png");
    mGraphControlButton->setResourceMap(resources);
    mGraphControlButton->setFixedSize(QSize(20, 20));

    mOptionsLayout->addWidget(mGraphControlButton);
    mOptionsLayout->addStretch();
    mOptionsLayout->setContentsMargins(1, 1, 1, 1);

    mWidgetLayout->addLayout(mValueRangeLayout);
    mWidgetLayout->addStretch();
    mWidgetLayout->addLayout(mOptionsLayout);
    mWidgetLayout->setContentsMargins(0, 0, 0, 0);

    backPalette.setBrush(QPalette::Window, QColor(49, 56, 64));
    this->setPalette(backPalette);
    this->setAutoFillBackground(true);
    this->setLayout(mWidgetLayout);
}

LineGraph::~LineGraph()
{
    for (int groupIndex = 0; groupIndex < mGroups.count(); groupIndex++)
    {
        delete(mGroups.at(groupIndex));
    }

    mGroups.clear();
}

const QSize LineGraph::sizeHint()
{
    return (QSize(200, 80));
}

const QSize LineGraph::minimumSizeHint()
{
    return (QSize(100, 80));
}

LineValuesGroup* LineGraph::addGroup(QString name, QString displayUnit, int displayPrecision)
{
    LineValuesGroup *newGroup = new LineValuesGroup();

    newGroup->setName(name);
    newGroup->setDisplayUnit(displayUnit);
    newGroup->setDisplayPrecision(displayPrecision);
    
    connect(newGroup, SIGNAL(dataChanged()), this, SLOT(slotGroupDataChanged()));
    mGroups.append(newGroup);

    return newGroup;
}

void LineGraph::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);

    updateMinMaxLabels();

    painter.setRenderHint(QPainter::Antialiasing);
    
    for (int groupIndex = 0; groupIndex < mGroups.count(); groupIndex++)
    {
        mGroups.at(groupIndex)->paint(painter, this->size());
    }
}

void LineGraph::updateMinMaxLabels()
{
    QString   maximums;
    QString   minimums;

    for (int groupIndex = 0; groupIndex < mGroups.count(); groupIndex++)
    {
        QString seperator    = " / ";
        QString maxValue     = QString("%1").arg(mGroups.at(groupIndex)->getMaximum(), 0, 'f', mGroups.at(groupIndex)->getDisplayPrecision());
        QString minValue     = QString("%1").arg(0.0f, 0, 'f', mGroups.at(groupIndex)->getDisplayPrecision());
        QString displayUnit  = mGroups.at(groupIndex)->getDisplayUnit();

        if (groupIndex != 0)
        {
            maximums.append(seperator);
            minimums.append(seperator);
        }

        maximums.append(maxValue);
        minimums.append(minValue);

        maximums.append(displayUnit);
        minimums.append(displayUnit);
    }

    mMaximumsLabel->setText(maximums);
    mMinimumsLabel->setText(minimums);
}

void LineGraph::slotOptionsClicked()
{
    emit optionsClicked();
}

void LineGraph::slotGroupDataChanged()
{
    update();
}

//////////////////////////////////////////////////////////////////////////////
// LineValuesGroup
//////////////////////////////////////////////////////////////////////////////
LineValuesGroup::LineValuesGroup()
{
    mName               = "";
    mDisplayUnit        = "";
    mDisplayPrecision   = 0;
    mMaxValue           = 0;
    mMaxValueSliding    = true;
}

LineValuesGroup::~LineValuesGroup()
{

}

QString LineValuesGroup::getName()
{
    return mName;
}

void LineValuesGroup::setName(QString name)
{
    mName = name;
}

QString LineValuesGroup::getDisplayUnit()
{
    return mDisplayUnit;
}

void LineValuesGroup::setDisplayUnit(QString displayUnit)
{
    mDisplayUnit = displayUnit;
}

int LineValuesGroup::getDisplayPrecision()
{
    return mDisplayPrecision;
}

void LineValuesGroup::setDisplayPrecision(int displayPrecision)
{
    mDisplayPrecision = displayPrecision;
}

float LineValuesGroup::getMaximum()
{
    return mMaxValue;
}

void LineValuesGroup::setMaximum(float value)
{
    if (mMaxValue != value)
    {
        mMaxValue = value;

        // Max changed, so scale will be different
        emit dataChanged();
    }
}

bool LineValuesGroup::getMaximumSliding()
{
    return mMaxValueSliding;
}

void LineValuesGroup::setMaximumSliding(bool sliding)
{
    if (mMaxValueSliding != sliding)
    {
        mMaxValueSliding = sliding;

        // Max may need recalculating (if sliding is now on)
        recalculateMaximum();
        emit dataChanged();
    }
}

LineValues* LineValuesGroup::addLine(QString name, QColor color)
{
    LineValues *newLine = new LineValues();
    
    newLine->setName(name);
    newLine->setColor(color);
    
    connect(newLine, SIGNAL(dataChanged()), this, SLOT(slotLineDataChanged()));    
    mLines.append(newLine);

    return newLine;
}

void LineValuesGroup::paint(QPainter &painter, QSize size)
{
    // Without a max value we can't scale to anything meaningful
    if (mMaxValue == 0)
    {
        return;
    }
    
    // Shift everything down by the height and negate it (our values go to 0,0 at bottom left, not 0,0 at top left like the normal widgets)
    // When shifting down we need to take the scale into consideration (reverse the scale operations), and account for a 1px border all around
    QPointF translateOffset  = QPointF(0, -(size.height() * (mMaxValue / size.height())));
    // Divide how many possible data points over the width
    float scaleX             = (float)size.width() / (MAX_NUM_VALUES - 1);
    // Divide the value over the height using the current max usage value
    // Negate the scale so up is +ve Y, not -ve like normal widgets
    float scaleY             = -(size.height() / mMaxValue);        

    painter.save();
    painter.scale(scaleX, scaleY);
    painter.translate(translateOffset);    

    for (int lineIndex = 0; lineIndex < mLines.count(); lineIndex++)
    {
        mLines.at(lineIndex)->paint(painter);
    }

    painter.restore();
}

void LineValuesGroup::slotLineDataChanged()
{
    // Line data has changed, so we may have a new maximum
    recalculateMaximum();
    emit dataChanged();
}

void LineValuesGroup::recalculateMaximum()
{
    if (!mMaxValueSliding)
    {
        return;
    }   

    mMaxValue = 0;

    for (int lineIndex = 0; lineIndex < mLines.count(); lineIndex++)
    {
        // Calculate the group maximum as a the largest active line maximum
        if (mLines.at(lineIndex)->getActive() && mLines.at(lineIndex)->getMaximum() > mMaxValue)
        {
            mMaxValue = mLines.at(lineIndex)->getMaximum();
        }
    }
}


//////////////////////////////////////////////////////////////////////////////
// LineValues
//////////////////////////////////////////////////////////////////////////////
LineValues::LineValues()
{
    // Pad the graph out with starting data (0 = flatline)
    for (int i = 0; i < MAX_NUM_VALUES; i++)
    {
        mValues.append(0);
    }

    mName      = "";
    mActive    = false;
    mMaxValue  = 0;

    mLinePen.setColor(Qt::white);
    mLinePen.setWidth(2);
    mLinePen.setCosmetic(true);
}

LineValues::~LineValues()
{

}

QString LineValues::getName()
{
    return mName;
}

void LineValues::setName(QString name)
{
    mName = name;
}

QColor LineValues::getColor()
{
    return mLinePen.color();
}

void LineValues::setColor(QColor color)
{
    mLinePen.setColor(color);
}

bool LineValues::getActive()
{
    return mActive;
}

void LineValues::setActive(bool active)
{
    if (mActive != active)
    {
        mActive = active;
        emit dataChanged();
    }
}

float LineValues::getMaximum()
{
    return mMaxValue;
}

void LineValues::addValue(float value)
{
    float oldValue = 0;

    mValues.append(value);
    oldValue = mValues.takeFirst();

    recalculateMaximum(value, oldValue);
    emit dataChanged();
}

void LineValues::paint(QPainter &painter)
{
    if (mActive)
    {
        QPainterPath path(QPointF(0, mValues.at(0)));

        // Start from 1, we need atleast 2 values for a line
        for (int i = 1; i < mValues.count(); i++)
        {
            path.lineTo(QPointF(i, mValues.at(i)));
        }

        painter.setPen(mLinePen);
        painter.drawPath(path);
    }
}

void LineValues::recalculateMaximum(float inValue, float outValue)
{   
    // If the newly added value is larger, easy update
    if (inValue > mMaxValue)
    {
        mMaxValue = inValue;
    }
    // If the old (just removed) value is the current max, search for the new max
    else if (outValue == mMaxValue)
    {
        mMaxValue = 0;
        
        for (int i = 0; i < mValues.count(); i++)
        {
            if (mValues.at(i) > mMaxValue)
            {
                mMaxValue = mValues.at(i);
            }
        }
    }
}
