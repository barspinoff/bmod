
#include "collapsible_subsection.h"
#include <QHeaderView> // To hide row + column headings from QTableWidget
#include <QCheckBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QScrollBar> 
#include <QPainter>
#include <QEvent>
#include <QSlider>
#include <QLabel>
#include <QDoubleValidator>



/*static*/PixmapButton* Utils::createPlayStopButton()
{
    PixmapButton *button;
    QMap<int, QString> resources;
    resources.insert(PixmapButton::Default, ":/icon-play-up.png");
    resources.insert(PixmapButton::Down, ":/icon-play-down.png");
    resources.insert(PixmapButton::Checked, ":/icon-stop-up.png");
    resources.insert(PixmapButton::CheckedDown, ":/icon-stop-down.png");
		
    button = new PixmapButton(resources);
    button->setFixedSize(QSize(20, 20));
    button->setCheckable(true);
    button->setHitRect(QRect(3, 3, 17, 17));

    return button;
}

/*static*/PixmapButton* Utils::createAddButton()
{
    PixmapButton *button;
    QMap<int, QString> resources;
    resources.insert(PixmapButton::Default, ":/icon-add-up.png");
    resources.insert(PixmapButton::Down, ":/icon-add-down.png");
	
    button = new PixmapButton(resources);
    button->setFixedSize(QSize(20, 20));
    button->setHitRect(QRect(3, 3, 17, 17));

    return button;
}

/*

        #### CollapsibleSubsection Widget ####
*/
CollapsibleSubsection::CollapsibleSubsection(QString title, QWidget *parent) : QFrame(parent)
{
    mExpanded = true;
    mNumRows = 0;

    mTableLayout = new QGridLayout();
    mTableLayout->setColumnStretch(1, 0);
    mTableLayout->setContentsMargins(8, 2, 4, 4);

    mTable = new QWidget();
    mTable->setLayout(mTableLayout);
      
    mCollapseButton = new CollapseButton(title);

    QVBoxLayout *layout = new QVBoxLayout();
    layout->addWidget(mCollapseButton);
    layout->addWidget(mTable);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    setLayout(layout);

    //mTable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    //this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    this->setLineWidth(10);
    //this->setMinimumWidth(140);

    this->setStyleSheet("CollapsibleSubsection {"
		"border: 1px solid gray;"
		"border-radius: 3px; "
        "background-color: rgb(225, 225, 225);}");

    connect(mCollapseButton, SIGNAL(stateChanged( bool )), this, SLOT(slotSetExpanded( bool )));
}


CollapsibleSubsection::~CollapsibleSubsection(){}

void CollapsibleSubsection::slotSetExpanded(bool checked)
{
    mCollapseButton->setChecked(checked);

    if (checked)
    {
        mTable->show();
    }
    else
    {
        mTable->hide();
    }
    
    //emit sizeChanged();
}


#if 0
    unsigned int CollapsibleSubsection::getMinWidth()
    {
        //return mTable->sizeHint().width();
        return 0; //FIX ME!!
    }
#endif


bool CollapsibleSubsection::clearAllData()
{
    // This resets the contents of the table so numRows = 0
    
    mNumRows = 0;
    delete mTable;
    mTable = new QWidget();
    mTableLayout = new QGridLayout();
    mTableLayout->setColumnStretch(1, 0);
    mTableLayout->setContentsMargins(8, 2, 4, 4);
    mTable->setLayout(mTableLayout);
    this->layout()->addWidget(mTable);

    return true;
}

bool CollapsibleSubsection::addWidget(QString name, QWidget *widget)
{
    int rowIndex = mNumRows++;

    QLabel *itemName = new QLabel(name, this);

    mNameList.append(itemName);
    mWidgetList.append(widget);
    mVisibleRows.append(true);
    
    mTableLayout->addWidget(itemName, rowIndex, 0);
    mTableLayout->addWidget(widget,   rowIndex, 1);

    return true;
}

bool CollapsibleSubsection::setWidgetVisible(QWidget *widget, bool visible) //untested!
{
    QWidget *itemName;
    int rowIndex = mWidgetList.indexOf(widget);

    if (rowIndex == -1)
    {
        return false;
    }
    itemName = mNameList[rowIndex];
    
    if (visible)
    {   
        if (!mVisibleRows[rowIndex])
        {
            mTableLayout->addWidget(itemName, rowIndex, 0);
            mTableLayout->addWidget(widget,   rowIndex, 1);
            itemName->show();
            widget->show();
            mVisibleRows[rowIndex] = true;
        }
    }
    else
    {
        mTableLayout->removeWidget(itemName);
        mTableLayout->removeWidget(widget);
        itemName->hide();
        widget->hide();
        mVisibleRows[rowIndex] = false;
    }

    return true;
}

bool CollapsibleSubsection::setExpandable(bool expandable)
{
    slotSetExpanded(expandable);
    mCollapseButton->setEnabled(expandable);
    
    return true;
}

bool CollapsibleSubsection::setExpanded(bool expanded)
{
    if (mCollapseButton->isEnabled())
    {
        slotSetExpanded(expanded);
    }

    return true;
}

/*

        #### Collapse Button ####
*/
CollapseButton::CollapseButton(QString title, QWidget *parent) : QFrame(parent)
{
    QHBoxLayout *hbox = new QHBoxLayout();
    mTitle = title;
    mLabel = new QLabel(mTitle);

    QMap<int, QString> resources;
    resources.insert(PixmapButton::Default, ":/icon-item-collapsed.png");
	resources.insert(PixmapButton::Down, ":/icon-item-extended.png");
	
	mButton = new PixmapButton(resources);
	mButton->setFixedSize(QSize(9, 9));
	mButton->setHitRect(QRect(-8, -8, 117, 117));
    mButton->setCheckable(true);
    mButton->setChecked(true);

    hbox->addWidget(mButton);
    hbox->addSpacing(4);
    hbox->addWidget(mLabel);
    hbox->setContentsMargins(6, 4, 14, 4);
    
    this->setStyleSheet("QLabel {"
		"border: 1px solid gray;"
		"border-radius: 3px;"
        "background-color: rgb(245, 245, 245);}");

    this->setLayout(hbox);
    
    connect(mButton, SIGNAL(stateChanged(bool)), this, SIGNAL(stateChanged(bool)));
}

void CollapseButton::mousePressEvent(QMouseEvent *evt)
{
    mButton->click();
}

void CollapseButton::setChecked(bool checked)
{
    mButton->setChecked(checked);
}

void CollapseButton::enterEvent( QEvent* )
{
    if(this->isEnabled())
    {
#if 0
	    mLabel->setText(

            QString("<html>"
            "<font color=#202020>%0</font>"
                    "</html>").arg(mTitle));

#else
        mLabel->setStyleSheet("QFrame {"
            "background-color: rgb(235, 235, 235);}");
#endif
    }
}

void CollapseButton::leaveEvent( QEvent* )
{
#if 0
    if(this->isEnabled())
    {
	    mLabel->setText(

            QString("<html>"
                            "<font color=#000000>%0</font>"
                    "</html>").arg(mTitle));
    }
#else
    mLabel->setStyleSheet("QFrame {"
        "background-color: rgb(245, 245, 245);}");
#endif
}


/*

        #### PixmapButton Widget ####
*/

void PixmapButton::setResourceMap( const QMap<int, QString>& resources )
{
	m_resources = resources;
	update();
}

bool PixmapButton::hitButton( const QPoint& pos ) const
{
	if(m_hitrect.isValid())
	{
		return m_hitrect.contains(pos);
	}

	return true;
}

void PixmapButton::paintEvent( QPaintEvent* )
{
	QPainter painter(this);
	QPixmap pixmap;

	if(isDown())
	{
		if(isChecked())
		{
			pixmap = m_resources.value(CheckedDown);
		}

		if(pixmap.isNull())
		{
			pixmap = m_resources.value(Down);
		}
	}
	else
	{
		if(isChecked())
		{
			pixmap = m_resources.value(Checked);

			if(pixmap.isNull())
			{
				pixmap = m_resources.value(Down);
			}
		}

		if(pixmap.isNull() && m_ishovering)
		{
			pixmap = m_resources.value(Highlight);
		}
	}

	if(pixmap.isNull())
	{
		pixmap = m_resources.value(Default);
	}

	painter.drawPixmap(rect(), pixmap);
}

void PixmapButton::enterEvent( QEvent* )
{
	m_ishovering = true;
	update();
}

void PixmapButton::leaveEvent( QEvent* )
{
	m_ishovering = false;
	update();
}

void PixmapButton::nextCheckState()
{
    if (isCheckable())
    {
        setChecked(!isChecked());
        emit stateChanged(isChecked());
    }
}

/*

        #### Pixmap Widget ####
*/

class PixmapWidget : public QWidget
{
public:
	PixmapWidget( const QPixmap& pixmap, QWidget* parent = 0 )
		: QWidget(parent), m_pixmap(pixmap)
	{ }

protected:
	void paintEvent( QPaintEvent* );

private:
	QPixmap m_pixmap;
};

void PixmapWidget::paintEvent( QPaintEvent* )
{
	QPainter painter(this);
	painter.fillRect(rect(), palette().brush(QPalette::Window));
	painter.drawPixmap(QPoint((width() - m_pixmap.width())/2, (height() - m_pixmap.height())/2), m_pixmap);
}



/*

        #### Search Field ####
*/


SearchField::SearchField( QWidget* parent )
	: QFrame(parent), m_isactive(false)
{
	static const int STRETCH_MAX = 1;

	QPalette pal = palette();
	pal.setColor(QPalette::Window, QColor(173, 223, 225));

	m_search = new PixmapWidget(QPixmap(":/icon-flat-search.png"));
	m_search->setFixedWidth(20);
	m_search->setPalette(pal);

	pal.setColor(QPalette::Window, QColor(255, 255, 255));

	m_clear = new PixmapWidget(QPixmap(":/icon-flat-close.png"));
	m_clear->installEventFilter(this);
	m_clear->setFixedWidth(20);
	m_clear->setPalette(pal);
	m_clear->hide();

	m_edit = new QLineEdit;
	m_edit->installEventFilter(this);
	m_edit->setFocusPolicy(Qt::ClickFocus);
	m_edit->setFrame(false);
	/*m_edit->setStyleSheet("QLineEdit {"
		"background-color: rgb(67, 80, 94) }");*/ 
	connect(m_edit, SIGNAL(textChanged(const QString&)), this, SIGNAL(textChanged(const QString&)));
	connect(m_edit, SIGNAL(textChanged(const QString&)), this, SLOT(makeActive(const QString&)));

	QHBoxLayout *layout = new QHBoxLayout;
	layout->setMargin(0);
	layout->setSpacing(0);
	layout->addWidget(m_edit, STRETCH_MAX);
	layout->addWidget(m_clear);
	layout->addWidget(m_search);
	setLayout(layout);
	
	setStyleSheet("QFrame {"
		"border: 2px solid lightblue;"
		"border-radius: 5px; }");

	setFocusProxy(m_edit);
	setFocusPolicy(Qt::ClickFocus);
}

void SearchField::setText( const QString& text )
{
	m_edit->setText(text);
}

QString SearchField::getText() const
{
	return m_edit->text();
}

void SearchField::clear()
{
	m_edit->clear();
}

bool SearchField::eventFilter( QObject* o, QEvent* e )
{
	if(o == m_clear)
	{
		if(e->type() == QEvent::MouseButtonPress)
		{
			clear();
		}
	}

	return false;
}

void SearchField::makeActive( const QString& text )
{
	bool active = !text.isEmpty();

	if(active && !m_isactive)
	{
		m_clear->show();
	}
	else if(!active && m_isactive)
	{
		m_clear->hide();
	}

	m_isactive = active;
}

/*
     ###  Numeric Text Box  ### 
 
*/

NumericTextBox::NumericTextBox(QString name, QDoubleValidator *validator, QWidget *parent) : QFrame(parent)
{
    QHBoxLayout *layout = new QHBoxLayout();
    mNumDecimals = validator->decimals();

    if (!name.isEmpty()) 
    {
        mLabel = new QLabel(name);
        layout->addWidget(mLabel, 0, Qt::AlignLeft);
        layout->setContentsMargins(4, 1, 1, 1);
        layout->setSpacing(2);
	    
        this->setStyleSheet("NumericTextBox {"
		    "border: 1px solid gray;"
		    "border-radius: 2px; }");
    }
    else
    {
        mLabel = NULL;
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
    }
    
    mTextBox = new QLineEdit();
    mTextBox->setValidator(validator);
    layout->addWidget(mTextBox, 1, Qt::AlignLeft);

    this->setLayout(layout);

    connect(mTextBox, SIGNAL(textEdited(QString)), this, SIGNAL(valueChanged()));
    connect(mTextBox, SIGNAL(editingFinished()),   this, SIGNAL(editingFinished()));
}

NumericTextBox::~NumericTextBox()
{
    if (mLabel)
    {
        delete mLabel;
    }

    delete mTextBox;
}

void NumericTextBox::setValue(float value)
{
    float minimumValue = 1;
    float absValue = value > 0 ? value : -value;
    QString valueString;

    for (unsigned int count = 0; count < mNumDecimals; ++count)
    {
        minimumValue *= 0.1f;
    }

    if (absValue > minimumValue)
    {
        valueString = QString("%0").arg(value); 
        if (valueString.contains('.'))
        {
            valueString.truncate(valueString.lastIndexOf('.') + mNumDecimals + 1);
        }       
    }
    else
    {
        valueString = QString("0");   
    }

    mTextBox->setText(valueString);
}

float NumericTextBox::getValue()
{
    return mTextBox->text().toFloat();
}


/*
     ###  Enhanced Slider  ### 
 
*/

EnhancedSlider::EnhancedSlider(float min, float max, float value, int sliderResolution, int numDecimals)//, float ratio)
{
    initInternal(sliderResolution, numDecimals);

    //mRatio = ratio;
    init(min, max, value);
}

EnhancedSlider::EnhancedSlider(int sliderResolution, int numDecimals)
{
    initInternal(sliderResolution, numDecimals);
}

void EnhancedSlider::initInternal(int sliderResolution, int numDecimals)
{
    QHBoxLayout *layout = new QHBoxLayout();
    QDoubleValidator *doubleValidator = new QDoubleValidator(this);
    
    mMarkerValue = -1;
    mSliderResolution = sliderResolution;
    mUserModification = true;

    mSlider = new QSlider();
    mSlider->setOrientation(Qt::Horizontal);
    mSlider->setMinimum(0);
    mSlider->setMaximum(mSliderResolution);
    mSlider->setMinimumWidth(96);
    mSlider->setSizeIncrement(5,0);
    
    mLabelMin = new QLabel();
    mLabelMax = new QLabel();

    doubleValidator->setTop(mMaxValue);
    doubleValidator->setBottom(mMinValue);
    doubleValidator->setDecimals(numDecimals);
    mTextValue = new NumericTextBox("", doubleValidator);
    mTextValue->setMinimumWidth(24);
    mTextValue->setMaximumWidth(32);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(mLabelMin , 0);
    layout->addSpacing(4);
    layout->addWidget(mSlider, 3);
    layout->addSpacing(4);
    layout->addWidget(mLabelMax, 0);
    layout->addSpacing(6);
    layout->addWidget(mTextValue, 1);
    
    this->setLayout(layout);
    this->setMinimumWidth(this->minimumSizeHint().width());
    
    connect(mSlider, SIGNAL( valueChanged(int) ), this, SLOT( slotUpdateTextFromSlider() ));
    connect(mTextValue, SIGNAL( valueChanged() ), this, SLOT( slotUpdateSliderFromText() ));
}

void EnhancedSlider::slotUpdateTextFromSlider()
{
    if (mUserModification)
    {
        float value = getValueFromSlider();
        mUserModification = false;
        mTextValue->setValue(value);
        mUserModification = true;
        emit valueChanged(value);
    }
}

void EnhancedSlider::slotUpdateSliderFromText()
{
    if (mUserModification)
    {
        float value = mTextValue->getValue();
        
        if (value > mMaxValue)
        {
            value = mMaxValue;
            mTextValue->setValue(value);
        }

        if (value < mMinValue)
        {
            value = mMinValue;
            mTextValue->setValue(value);
        }

        mUserModification = false;
        setSliderValue(value);
        mUserModification = true;
        emit valueChanged(value);
    }
}

void EnhancedSlider::init(float min, float max, float value)
{
    setValue(value);
    mMinValue = min;
    mMaxValue = max;
    mLabelMin->setText(QString("%0").arg(mMinValue));
    mLabelMax->setText(QString("%0").arg(mMaxValue));
}


float EnhancedSlider::getValue() const
{
    return mTextValue->getValue();
}
void EnhancedSlider::setValue(float value)
{
    setSliderValue(value);
    mTextValue->setValue(value);
}

void EnhancedSlider::setSliderValue(float value)
{
    int sliderValue = mSliderResolution * ((value - mMinValue) / (mMaxValue - mMinValue));
    mSlider->setValue(sliderValue);
}

float EnhancedSlider::getValueFromSlider() const
{
    return mMinValue + ((mSlider->value() / (float)mSliderResolution) * (mMaxValue - mMinValue));
}

void EnhancedSlider::setMaximum(float max)
{
    float currenValue = getValue();
    mMaxValue = max;
    setValue(currenValue);
}

void EnhancedSlider::setMinimum(float min)
{
    float currenValue = getValue();
    mMinValue = min;
    setValue(currenValue);
}

void EnhancedSlider::setMarkerValue(float value)
{
    mMarkerValue = ((value - mMinValue) / (mMaxValue - mMinValue));
    this->update();
}

void EnhancedSlider::paintEvent(QPaintEvent *ev)
{
    /*
        TODO: remove all these hardcoded numbers!!
    */
    if (mMarkerValue > 0)
    {
        int minY = 3, maxY = 20;
        int buffer = 6;
        int offsetX = mSlider->pos().x() - 7;
        int offsetY = mSlider->pos().y();
        int markerPositionX = buffer + (mMarkerValue * (mSlider->width() - (2 * buffer)) );

        QPainter painter(this);
        painter.setPen(Qt::red);
        painter.drawLine(offsetX + markerPositionX + buffer, offsetY + minY,
                         offsetX + markerPositionX + buffer, offsetY + maxY);
    }
}

/*
void EnhancedSlider::setNonLinear(float ratio) Not yet implemented!
{
    mRatio = ratio;
}*/