#include "helpers.h"

ProfilerSimpleLabel::ProfilerSimpleLabel(QWidget* parent, Qt::WindowFlags f)
    : QFrame(parent, f)
{
    m_alignment = Qt::AlignCenter;
    m_elidemode = Qt::ElideNone;
    m_textcolor = palette().text().color();

    setFrameShape(NoFrame);
    setFrameShadow(Plain);
}

QString ProfilerSimpleLabel::getText() const
{
    return m_text;
}

void ProfilerSimpleLabel::setText(const QString& text)
{
	if (m_text != text)
	{
		m_text = text;

        setMinimumSize(fontMetrics().size(0, m_text));
        setMaximumSize(fontMetrics().size(0, m_text));

        update();
	}
}

QColor ProfilerSimpleLabel::getColor() const
{
    return m_textcolor;
}

void ProfilerSimpleLabel::setColor(const QColor& color)
{
    if (m_textcolor != color)
    {
        m_textcolor = color;

        update();
    }
}

void ProfilerSimpleLabel::setAlignment(Qt::Alignment alignment)
{
    if (m_alignment != alignment)
    {
        m_alignment = alignment;
        update();
    }
}

void ProfilerSimpleLabel::setElideMode(Qt::TextElideMode mode)
{
    if (m_elidemode != mode)
    {
        m_elidemode = mode;
        update();
    }
}

void ProfilerSimpleLabel::paintEvent(QPaintEvent* e)
{
	QPainter painter(this);

    QString text = m_text;

    if (m_elidemode != Qt::ElideNone)
    {
        text = fontMetrics().elidedText(text, m_elidemode, rect().width());
    }

    painter.setPen(m_textcolor);
	painter.drawText(rect(), m_alignment, text);
	painter.end();

	QFrame::paintEvent(e);
}


void ProfilerPixmapButton::setResourceMap( const QMap<int, QString>& resources )
{
	m_resources = resources;
	update();
}

bool ProfilerPixmapButton::hitButton( const QPoint& pos ) const
{
	if(m_hitrect.isValid())
	{
		return m_hitrect.contains(pos);
	}

	return rect().contains(pos);
}

void ProfilerPixmapButton::paintEvent( QPaintEvent* )
{
	QString pixmap;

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

	QPainter painter(this);
	drawPixmap(&painter, rect(), pixmap);
}

void ProfilerPixmapButton::enterEvent( QEvent* )
{
	m_ishovering = true;
	update();
}

void ProfilerPixmapButton::leaveEvent( QEvent* )
{
	m_ishovering = false;
	update();
}


void ProfilerPixmapButton::drawPixmap( QPainter* painter, const QRect& rect, const QString& path )
{
	QPixmap pixmap;
	if(!QPixmapCache::find(path, pixmap))
	{
		pixmap.load(path);
		QPixmapCache::insert(path, pixmap);
	}

    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
	painter->drawPixmap(rect, pixmap);
    painter->restore();
}
