#include "utility_widgets.hpp"
#include "settings.hpp"

#if SUPPORT_LOGGING 
# include "logger.hpp"
#endif


#include <QEvent>
#include <QHBoxLayout>
#include <QWidget>
#include <QLineEdit>

//DirectoryLineEdit
#include <QFontMetrics>
#include <QApplication>
#include <QPushButton>
#include <QFileDialog>

//PixmapWidget
#include <QPaintEvent>
#include <QPainter>

//NumericTextBox
#include <QDoubleValidator>
#include <QLabel>

//EnhancedSlider
#include <QSlider>

namespace FSBANK
{



/*********************************
            PixmapWidget
**********************************/

class PixmapWidget : public QWidget
{
public:
	PixmapWidget( const QPixmap& pixmap, QWidget* parent = 0 )
		: QWidget(parent), m_pixmap(pixmap)
	{ }

protected:
	void paintEvent( QPaintEvent* )
    {
	    QPainter painter(this);
	    painter.fillRect(rect(), palette().brush(QPalette::Window));
	    painter.drawPixmap(QPoint((width() - m_pixmap.width())/2, (height() - m_pixmap.height())/2), m_pixmap);
    }

private:
	QPixmap m_pixmap;
};


/*********************************
            SearchField
**********************************/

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


/*********************************
            NumericTextBox
**********************************/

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

    if (absValue >= minimumValue)
    {
        valueString = QString("%0").arg(value); 
        if (valueString.contains('.'))
        {
            if (mNumDecimals != 0)
            {
                valueString.truncate(valueString.lastIndexOf('.') + mNumDecimals + 1);
            }
            else
            {
                valueString.truncate(valueString.lastIndexOf('.') + mNumDecimals);
            }
        }       
    }
    else
    {
        valueString = QString("%1").arg(minimumValue);   
    }

    mTextBox->setText(valueString);
}

float NumericTextBox::getValue()
{
    return mTextBox->text().toFloat();
}


/*********************************
            EnhancedSlider
**********************************/

EnhancedSlider::EnhancedSlider(float min, float max, float value, int sliderResolution, int numDecimals)//, float ratio)
{
    initInternal(sliderResolution, numDecimals);

    init(min, max, value);
}

EnhancedSlider::EnhancedSlider(int sliderResolution, int numDecimals)
{
    initInternal(sliderResolution, numDecimals);
    mMinValue = 0;
    mMaxValue = static_cast<float>(sliderResolution);
    setValue(sliderResolution);
}

void EnhancedSlider::init(float min, float max, float value)
{
    mMinValue = min;
    mMaxValue = max;
    setValue(value);
    mLabelMin->setText(QString("%0").arg(mMinValue));
    mLabelMax->setText(QString("%0").arg(mMaxValue));   
    
    // Set size of textbox
    {
        QString maxValueFormat = QString("0.%1f").arg( static_cast<const QDoubleValidator*>(mTextValue->textBox()->validator())->decimals() );
        QString maxValueString;
        maxValueString.sprintf( ("%" + maxValueFormat).toAscii() , mMaxValue);
        int textWidth = QFontMetrics( mTextValue->textBox()->font() ).width( maxValueString );

        //fixme: magic number
        const int padding = 6;
        mTextValue->textBox()->setFixedWidth( textWidth + padding );
    }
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
    mSlider->setSizeIncrement(5,0);
    
    mLabelMin = new QLabel();
    mLabelMax = new QLabel();

    doubleValidator->setTop(mMaxValue);
    doubleValidator->setBottom(mMinValue);
    doubleValidator->setDecimals(numDecimals);
    mTextValue = new NumericTextBox("", doubleValidator);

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

float EnhancedSlider::getValue() const
{
    return mTextValue->getValue();
}

void EnhancedSlider::setValue(float value)
{
    Q_ASSERT(mMinValue <= value && value <= mMaxValue);
    value = value <= mMinValue ? mMinValue : value;
    value = value >= mMaxValue ? mMaxValue : value;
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
        TODO: remove all these magic numbers!!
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

void ConditionalCheckBox::setEnabled(bool enabled)
{
    if (enabled)
    {
        if (isEnabled() == false)
        {
            setChecked(mOldState);
        }
    }
    else
    {
        if (isEnabled() == true)
        {
            mOldState = isChecked();
        }
        setChecked(false);
    }
    QCheckBox::setEnabled(enabled);
}

/*********************************
         DirectoryLineEdit
**********************************/
EnhancedDirectoryLineEdit::EnhancedDirectoryLineEdit(QWidget *parent) : QWidget(parent)
{
    mLineEdit = new DirectoryLineEdit();

    mExplore = new QPushButton("...");   
    mExplore->setFixedWidth(22);
    Q_CONNECT( mExplore, SIGNAL( clicked() ), this, SLOT( browseForPath() ) );
    Q_CONNECT( mLineEdit, SIGNAL( pathChanged(const QString&) ), this, SIGNAL( pathChanged(const QString&) ) );

    QHBoxLayout *layout = new QHBoxLayout();
    layout->addWidget(mLineEdit);
    layout->addWidget(mExplore);

    setLayout(layout);
}

void EnhancedDirectoryLineEdit::resizeEvent( QResizeEvent *e )
{
    mLineEdit->elideText();
}

void EnhancedDirectoryLineEdit::browseForPath()
{    
    QFileDialog dialog(this);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setDirectory( mLineEdit->path() );
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setViewMode(QFileDialog::Detail);
    if ( !dialog.exec() ) return;
    QString selectedPath = dialog.selectedFiles().at(0);
    if ( selectedPath.isEmpty() ) return;

    setPath(selectedPath, false);
}


DirectoryLineEdit::DirectoryLineEdit(QWidget *parent) : QLineEdit(parent)
{
    QCompleter *completer = new QCompleter(this);
    completer->setModel(new QDirModel(QStringList(), QDir::Dirs, QDir::Unsorted));
    setCompleter(completer);
}

void DirectoryLineEdit::focusInEvent( QFocusEvent *e )
{
    // Ignore popups from the auto-complete
    if (e->reason() != Qt::PopupFocusReason)
    {
        setText( path() );
        end(false);
    }
    QLineEdit::focusInEvent( e );
}

void DirectoryLineEdit::focusOutEvent( QFocusEvent *e )
{
    setPath( QDir::cleanPath( this->text() ), true );
    QLineEdit::focusOutEvent( e );
}

void DirectoryLineEdit::keyPressEvent( QKeyEvent *e )
{
    if (e->key() == Qt::Key_Return ||
        e->key() == Qt::Key_Enter)
    {
        if ( completer()->currentCompletion().isEmpty() )
        {
            e->accept();
            clearFocus();
        }
    }
    e->ignore();
    QLineEdit::keyPressEvent( e );
}

bool DirectoryLineEdit::setPath(const QString& path, bool createDir)
{
    QDir dir(path);
    if ( dir.exists() )
    {
        setPathInternal(path);
    }
    else
    {
        QString newDirName = dir.dirName();
        if (!createDir || !dir.cdUp())
        {
            return false;
        }

        QMessageBox::StandardButton ret = 
            QMessageBox::question(static_cast<QWidget*>(parent()), tr("FSBank Ex"),
                             tr("The directory '%0' does not exist, would you "
                                "like it to be created?").arg(newDirName),
                             QMessageBox::Ok | QMessageBox::Cancel);

        if (ret == QMessageBox::Ok)
        {
            if ( dir.mkdir(newDirName) )
            {
                setPathInternal(path);
            }
            else
            {
#if SUPPORT_LOGGING
                PRINT_ERR("unable to create directory '%s'", 
                    newDirName.toAscii().constData());
#endif
            }
        }
        else
        {
            return false;
        }
    }

    elideText();

    return true;
}

void DirectoryLineEdit::elideText()
{
    QFontMetrics metrics( font() ) ;

    //FIXME: magic number
    int textWidth = width() - 3;
    QString elidedPath = metrics.elidedText(mPath, Qt::ElideMiddle, textWidth);
    setText( elidedPath );
}

void DirectoryLineEdit::setPathInternal(const QString& path)
{
    mPath = path;
    emit pathChanged(mPath);
}




} //FSBANK