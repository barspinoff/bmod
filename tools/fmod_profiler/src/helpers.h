#ifndef HELPERWIDGETS_H
#define HELPERWIDGETS_H

#include <QtGui>

class ProfilerSimpleLabel : public QFrame
{
public:
	ProfilerSimpleLabel(QWidget* parent = 0, Qt::WindowFlags f = 0);

    QString getText() const;
	void setText(const QString& text);
    QColor getColor() const;
    void setColor(const QColor& color);
    void setAlignment(Qt::Alignment alignment);
    void setElideMode(Qt::TextElideMode mode);

protected:
	void paintEvent(QPaintEvent *e);

private:
	QString m_text;
    QColor m_textcolor;
    Qt::Alignment m_alignment;
    Qt::TextElideMode m_elidemode;
};


class ProfilerPixmapButton : public QAbstractButton
{
public:
	enum ButtonState { Default, Down, Checked, CheckedDown, Highlight };

	ProfilerPixmapButton( QWidget* parent = 0 )
		: QAbstractButton(parent), m_ishovering(false)
	{ }

	ProfilerPixmapButton( const QMap<int, QString>& resources, QWidget* parent = 0 )
		: QAbstractButton(parent), m_resources(resources), m_ishovering(false)
	{ }

	void setResourceMap( const QMap<int, QString>& resources );

	void setHitRect( const QRect& rect ) { m_hitrect = rect; }

    static void drawPixmap ( QPainter* painter, const QRect& rect, const QString& path );

protected:
	bool hitButton( const QPoint& pos ) const;
	void paintEvent( QPaintEvent* );
	void enterEvent( QEvent* );
	void leaveEvent( QEvent* );

	QMap<int, QString> m_resources;
	QRect m_hitrect;
	bool m_ishovering;
};

#endif // HELPERWIDGETS_H
