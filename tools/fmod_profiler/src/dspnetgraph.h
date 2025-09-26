#ifndef DSPNETGRAPH_H
#define DSPNETGRAPH_H

#include <QBrush>
#include <QFrame>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QLine>
#include <QList>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPoint>
#include <QStack>
#include <QString>
#include <QWidget>
#include "dspnettree.h"

#define NODE_SIZE_X                 120     // Absolute width of the node 
#define NODE_SIZE_Y                 45      // Absolute height of the node 
#define NODE_DYNAMIC_COLOR_PADDING  3       // Padding in (from absolute) for background color (node edge rounding)
#define NODE_TEXT_PADDING           5       // Padding in (from absolute) to contain the text
#define NODE_TEXT_SHADOW_OFFSET     1       // Offset pixels down for text shadows

#define GRAPH_NODE_SPACER_X         80      // Horizontal gap between nodes
#define GRAPH_NODE_SPACER_Y         20      // Vertical gap between nodes
#define GRAPH_PADDING               10      // Padding around the entire graph so nodes aren't right in the corners
#define GRAPH_MAX_END_NODES         2       // Number of nodes on either end of the '...' excessive node indicator
#define GRAPH_MAX_ZOOM              2.0f    // Maximum zoom level for the graph
#define GRAPH_MIN_ZOOM              0.5f    // Minimum zoom level for the graph

typedef struct DSPNetGraphicalNode
{
    QString         mName;
    QPoint          mPosition;
    bool            mIsActive;
    bool            mIsBypass;
    float           mInclusiveUsage;
    float           mExclusiveUsage;
    QList<float>    mChannelVolumes;
} DSPNetGraphicalNode;

class DSPNetGraph : public QWidget
{
    Q_OBJECT

  private:
      
    DSPNetTree                 *mDSPNetTree;
    QList<DSPNetGraphicalNode> *mRenderNodeList;
    QList<QLine>               *mRenderLineList;
    QList<QPoint>              *mRenderCompressorList;
    QHash<int, QPoint>         *mProcessedNodeList;

    QFont                       mNodeTextFont;
    QFont                       mCompressorFont;
    QImage                      mNodeFaceImage;
    QPen                        mNodeTextActivePen;
    QPen                        mNodeTextInactivePen;
    QPen                        mNodeTextShadowPen;
    QPen                        mLinePen;
    QPen                        mCompressorPen;
    QColor                      mNodeActiveColor;
    QColor                      mNodeInactiveColor;
    QColor                      mNodeBypassColor;
    QColor                      mNodeVolumeBarBackColor;
    QColor                      mNodeVolumeBarLevelColor;
    QColor                      mNodeVolumeBarClippedColor;

    float                       mScale;
    int                         mCurrentTreeHeight;
    QPoint                      mGraphExtremes;
    bool                        mShowInactiveInputs;
    bool                        mShowExcessiveInputs;
    bool                        mShowCPUUsage;
    bool                        mShowVolumes;
    float                       mMinCPUUsage;
    float                       mMaxCPUUsage;
    bool                        mInclusiveCPUUsage;

    void                        paintEvent(QPaintEvent *e);
    void                        updateGraphicSize();
    void                        updateWidgetSize();
    void                        processNodes(DSPNetNode *node, QPoint parentPosition, unsigned int parentChildIndex, unsigned int parentChildCount);
    void                        renderTree(QPainter *painter);

  private slots:

    void                        slotProcessTree();

  public:

    DSPNetGraph(DSPNetTree *dspNetTree, QWidget* parent = NULL, Qt::WindowFlags flags = 0);
    ~DSPNetGraph();

    void                        setShowExcessiveInputs(bool show);
    void                        setShowInactiveInputs(bool show);
    void                        setShowCPUUsage(bool show);
    void                        setShowVolumeLevels(bool show);
    void                        setMinCPUUsage(float min);
    void                        setMaxCPUUsage(float max);
    void                        setInclusiveCPUUsage(bool inclusive);
    float                       getScale();
    void                        setScale(float scale);
    void                        saveTree(QString fileName);
};

#endif // DSPNETGRAPH_H
