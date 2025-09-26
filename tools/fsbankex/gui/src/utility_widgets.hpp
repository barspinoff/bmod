#ifndef UTILITY_WIDGETS_HPP
#define UTILITY_WIDGETS_HPP

/*      UTILITY WIDGETS
 *
 *  These are random bits and pieces recycled from sandbox/designer
 *
 *
 */

#include <QFrame>
#include <QCheckBox>
#include <QLineEdit>

#include <QValidator>
#include <QMessageBox>
#include <QCompleter> //move to cpp
#include <QDirModel> //move to cpp

#include "utility_functions.hpp" //for Q_CONNECT

class QWidget;
class QLineEdit;
class QDoubleValidator;
class QLabel;
class QSlider;


namespace FSBANK
{

    class SearchField : public QFrame
    {
	    Q_OBJECT
    public:
	    SearchField( QWidget* parent = 0 );

	    void setText( const QString& text );
	    QString getText() const;
	    void clear();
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


    class NumericTextBox : public QFrame
    {
        Q_OBJECT

    public:
        NumericTextBox(QString name, QDoubleValidator *validator, QWidget *parent = 0);
        ~NumericTextBox();

        void setValue(float value);
        float getValue();
        QLineEdit* textBox() { return mTextBox; }
        QLabel*    label()   { return mLabel; }

    signals:
        void valueChanged();
        void editingFinished();

    private:
        QLabel    *mLabel;
        QLineEdit *mTextBox;
        unsigned int mNumDecimals;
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

        int             mSliderResolution;
        float           mMarkerValue;
        float           mMinValue;
        float           mMaxValue;
        bool            mUserModification;
        //float           mRatio;  Not yet implemented!
        QLabel         *mLabelMin;
        QLabel         *mLabelMax;
        NumericTextBox *mTextValue;
        QSlider        *mSlider;        
        
    private slots:
        void slotUpdateTextFromSlider();
        void slotUpdateSliderFromText();

    signals:
        void valueChanged(float value);
    };

    class ConditionalCheckBox : public QCheckBox
    {
    public:
        ConditionalCheckBox(QWidget *parent = NULL) : QCheckBox(parent) {}
        ConditionalCheckBox(QString text, QWidget *parent = NULL) : QCheckBox(text, parent), mOldState(false) {}
        void setEnabled(bool enabled);
        void enable() { setEnabled(true); }
        void disable() { setEnabled(false); }
    private:
        bool mOldState;
    };

    class DirectoryLineEdit : public QLineEdit
    {
        Q_OBJECT

        friend class EnhancedDirectoryLineEdit;

    public:
        DirectoryLineEdit(QWidget *parent = NULL);

        QString path() { return mPath; }
        bool setPath(const QString& path, bool createDir);
        
    signals:
        void pathChanged(const QString&);

    protected:
        void elideText();
        void setPathInternal(const QString& path);

        // QWidget
        void focusOutEvent( QFocusEvent *e );
        void focusInEvent( QFocusEvent *e );
        void keyPressEvent( QKeyEvent *e );


    private:
        QString mPath;
    };

    class EnhancedDirectoryLineEdit : public QWidget
    {
        Q_OBJECT

    public:
        EnhancedDirectoryLineEdit(QWidget *parent = NULL);

        QString path() { return mLineEdit->path(); }

        bool setPath(const QString& path, bool createDir) 
        { return mLineEdit->setPath(path, createDir); }

    signals:
        void pathChanged(const QString&);

    protected:
        void resizeEvent( QResizeEvent *e );
        
    protected slots:
        void browseForPath();

    private:
        QPushButton       *mExplore;
        DirectoryLineEdit *mLineEdit;
    };

} //FSBANK
#endif //UTILITY_WIDGETS_HPP