#ifndef COLLABSIBLE_SUBSECTION_H
#define COLLABSIBLE_SUBSECTION_H

#include <QWidget>
#include <QFrame>
#include <QString>
#include <QMap>
#include <QAbstractButton>
#include <QList>

class QCheckBox;
class QLineEdit;
class QSlider;
class NumericTextBox;
class QLabel;
class QDoubleValidator;
class QGridLayout;


class PixmapButton;
class CollapseButton;


class Utils
{
public:
    static PixmapButton* createPlayStopButton();
    static PixmapButton* createAddButton();
};


class CollapsibleSubsection : public QFrame
{
    Q_OBJECT

public:
    CollapsibleSubsection(QString title, QWidget *parent = 0);
    ~CollapsibleSubsection();

    bool addWidget(QString name, QWidget *widget);
    bool setWidgetVisible(QWidget *widget, bool visible);
    bool setExpandable(bool expandable);
    bool setExpanded(bool expanded);
    bool clearAllData();

#if 0
    unsigned int getMinWidth();
#endif

private:
    CollapseButton  *mCollapseButton;
    QWidget         *mTable;  
    QGridLayout     *mTableLayout;
    QList<bool>      mVisibleRows;
    QList<QWidget*>  mNameList;
    QList<QWidget*>  mWidgetList;
    bool             mExpanded;
    int              mNumRows;

private slots:
    void     slotSetExpanded(bool checked);
signals:
    void     sizeChanged();
};

class CollapseButton : public QFrame
{
    Q_OBJECT

public:
    CollapseButton(QString title = "", QWidget *parent = 0);
    void setChecked(bool checked);

protected:
    QString          mTitle;
    QLabel          *mLabel;
    PixmapButton    *mButton;
    void mousePressEvent(QMouseEvent *evt);
    void enterEvent( QEvent* );
    void leaveEvent( QEvent* );

signals:
    void stateChanged(bool checked);
};

class PixmapButton : public QAbstractButton
{
    Q_OBJECT

public:
	enum ButtonState { Default, Down, Checked, CheckedDown, Highlight };

	PixmapButton( QWidget* parent = 0 )
		: QAbstractButton(parent), m_ishovering(false)
	{ }

	PixmapButton( const QMap<int, QString>& resources, QWidget* parent = 0 )
		: QAbstractButton(parent), m_resources(resources), m_ishovering(false)
	{ }

	void setResourceMap( const QMap<int, QString>& resources );

	void setHitRect( const QRect& rect ) { m_hitrect = rect; }

protected:
	bool hitButton( const QPoint& pos ) const;
	void paintEvent( QPaintEvent* );
	void enterEvent( QEvent* );
	void leaveEvent( QEvent* );
    void nextCheckState();

	QMap<int, QString> m_resources;
	QRect m_hitrect;
	bool m_ishovering;

signals:
    void stateChanged(bool checked);
};


class SearchField : public QFrame
{
	Q_OBJECT
public:
	SearchField( QWidget* parent = 0 );

	void setText( const QString& text );
	QString getText() const;

	void clear();

	// QFrame
	bool eventFilter( QObject*, QEvent* );

signals:
	void textChanged( const QString& text );

private slots:
	void makeActive( const QString& text );

private:
	bool m_isactive;

	QLineEdit *m_edit;
	QWidget *m_search;
	QWidget *m_clear;
};


class EnhancedSlider : public QWidget
{
    Q_OBJECT

public:
    EnhancedSlider        (int sliderResolution = 100, int numDecimals = 2);
    EnhancedSlider        (float min, float max, float value, int sliderResolution = 100, int numDecimals = 2);//, float ratio = 1.0f);
    void    setValue      (float value);
    void    setMarkerValue(float value);
    float   getValue      ()             const;
    void    setMaximum    (float max);
    void    setMinimum    (float max);
    //void    setNonLinear (float ratio); Not yet implemented!
    void    init          (float min, float max, float value);
    

protected:

    void    setSliderValue(float value);
    void    initInternal(int sliderResolution, int numDecimals);
    float   getValueFromSlider() const;
    void    paintEvent(QPaintEvent *ev);
    int                      mSliderResolution;
    float                    mMarkerValue;
    float                    mMinValue;
    float                    mMaxValue;
    bool                     mUserModification;
    //float                    mRatio;  Not yet implemented!
    QLabel                  *mLabelMin;
    QLabel                  *mLabelMax;
    NumericTextBox          *mTextValue;
    QSlider                 *mSlider;
    
    
private slots:
    void slotUpdateTextFromSlider();
    void slotUpdateSliderFromText();

signals:
    void valueChanged(float value);

};

class NumericTextBox : public QFrame
{
    Q_OBJECT

public:
    NumericTextBox(QString name, QDoubleValidator *validator, QWidget *parent = 0);
    ~NumericTextBox();

    void setValue(float value);
    float getValue();

signals:
    void valueChanged();
    void editingFinished();

private:
    QLabel    *mLabel;
    QLineEdit *mTextBox;
    unsigned int mNumDecimals;

};




#endif

