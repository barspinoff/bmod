#include "dspnetgraph.h"

DSPNetGraph::DSPNetGraph(DSPNetTree *dspNetTree, QWidget *parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    mDSPNetTree                 = dspNetTree;
    mRenderNodeList             = new QList<DSPNetGraphicalNode>();
    mRenderLineList             = new QList<QLine>();
    mRenderCompressorList       = new QList<QPoint>();
    mProcessedNodeList          = new QHash<int, QPoint>();

    mNodeTextActivePen          = QPen(QColor(255, 255, 255, 255), 1.0f);
    mNodeTextInactivePen        = QPen(QColor(113, 113, 113, 255), 1.0f);
    mNodeTextShadowPen          = QPen(QColor(  0,   0,   0, 128), 1.0f);
    mLinePen                    = QPen(QColor(200, 200, 200, 255), 2.0f);
    mCompressorPen              = QPen(QColor(200, 200, 200, 255), 1.0f);

    mNodeActiveColor            = QColor(66, 186, 255, 255);
    mNodeInactiveColor          = QColor(49,  56,  64, 255);
    mNodeBypassColor            = QColor(Qt::white);
    mNodeVolumeBarBackColor     = mNodeActiveColor.lighter();
    mNodeVolumeBarLevelColor    = QColor(Qt::darkGreen);
    mNodeVolumeBarClippedColor  = QColor(Qt::darkRed);

    mScale                      = 1.0f;
    mCurrentTreeHeight          = 0;
    mShowInactiveInputs         = false;
    mShowExcessiveInputs        = false;
    mShowCPUUsage               = false;
    mShowVolumes                = false;
    mInclusiveCPUUsage          = false;
    mMinCPUUsage                = 0;
    mMaxCPUUsage                = 100;

    connect(mDSPNetTree, SIGNAL(dspNetTreeUpdated()), this, SLOT(slotProcessTree()));

#ifdef Q_WS_MAC
    mNodeTextFont.setPointSize(9);
#else
    mNodeTextFont.setPointSize(7);
#endif
    mNodeTextFont.setStyleHint(QFont::SansSerif, QFont::PreferOutline);
    mNodeTextFont.setStretch(QFont::Expanded);

    mCompressorFont.setPointSize(24);

    updateGraphicSize();
}


DSPNetGraph::~DSPNetGraph()
{
    if (mRenderLineList)
    {
        delete(mRenderLineList);
        mRenderLineList = NULL;
    }

    if (mRenderNodeList)
    {
        delete(mRenderNodeList);
        mRenderNodeList = NULL;
    }

    if (mRenderCompressorList)
    {
        delete(mRenderCompressorList);
        mRenderCompressorList = NULL;
    }

    if (mProcessedNodeList)
    {
        delete(mProcessedNodeList);
        mProcessedNodeList = NULL;
    }
}

//////////////////////////////////////////////////////////////////////////////
// Public Functions
//////////////////////////////////////////////////////////////////////////////

void DSPNetGraph::setShowExcessiveInputs(bool show)
{
    mShowExcessiveInputs = show;
    slotProcessTree();
}


void DSPNetGraph::setShowInactiveInputs(bool show)
{
    mShowInactiveInputs = show;
    slotProcessTree();
}


void DSPNetGraph::setShowCPUUsage(bool show)
{
    mShowCPUUsage = show;
    update();   // Redraw the graph
}


void DSPNetGraph::setShowVolumeLevels(bool show)
{
    mShowVolumes = show;
    update();   // Redraw the graph
}


void DSPNetGraph::setMinCPUUsage(float min)
{
    if (min < mMaxCPUUsage && min >= 0)
    {
        mMinCPUUsage = min;
    }
    
    update();   // Redraw the graph
}


void DSPNetGraph::setMaxCPUUsage(float max)
{
    if (max > mMinCPUUsage && max <= 100)
    {
        mMaxCPUUsage = max;
    }

    update();   // Redraw the graph
}


void DSPNetGraph::setInclusiveCPUUsage(bool inclusive)
{
    mInclusiveCPUUsage = inclusive;
    update();   // Redraw the graph
}


float DSPNetGraph::getScale()
{
    return mScale;
}


void DSPNetGraph::setScale(float scale)
{
    // Hard limit the extents of zooming
    scale = (scale > GRAPH_MAX_ZOOM) ? GRAPH_MAX_ZOOM : scale;
    scale = (scale < GRAPH_MIN_ZOOM) ? GRAPH_MIN_ZOOM : scale;
    
    if (scale != mScale)
    {
        mScale = scale;

        // Update the scale of manually sized graphics and the graph size
        updateGraphicSize();
        updateWidgetSize();

        // Tell the widget to redraw itself (compresses multiple requests)
        update();
    }
}


void DSPNetGraph::saveTree(QString fileName)
{
    QImage image(this->size(), QImage::Format_ARGB32);
    QPainter painter(&image);
  
    image.fill(Qt::transparent);
    renderTree(&painter);
    image.save(fileName);
}

//////////////////////////////////////////////////////////////////////////////
// Private functions
//////////////////////////////////////////////////////////////////////////////

void DSPNetGraph::paintEvent(QPaintEvent *e)
{   
    QPainter painter(this);
    renderTree(&painter);
}


void DSPNetGraph::updateGraphicSize()
{
    /*
        Manually rescale graphics from the source image for best quality
    */
    QImageReader imgReader;

    imgReader.setFileName(":Profiler/node-faceplate.png");
    imgReader.setScaledSize(QSize(NODE_SIZE_X * mScale, NODE_SIZE_Y * mScale));
    mNodeFaceImage = imgReader.read();
}


void DSPNetGraph::updateWidgetSize()
{
    /*
        Set the size of the graph widget to a size big enough for all nodes 
        at the current scale
    */
    QSize graphSize;

    graphSize = QSize(mScale * (mGraphExtremes.x() + NODE_SIZE_X + GRAPH_PADDING), mScale * (mGraphExtremes.y() + NODE_SIZE_Y + GRAPH_PADDING));  
    
    this->setMinimumSize(graphSize);
    this->setMaximumSize(graphSize);
}


void DSPNetGraph::slotProcessTree()
{      
    DSPNetNode *dspNetHead = NULL;
    
    // Get the head of the DSP tree to process
    dspNetHead = mDSPNetTree->getDSPNetNodeHead();

    // Calculate where to draw everything
    processNodes(dspNetHead, QPoint(-1, -1), 0, 1);

    // Update the graph size
    updateWidgetSize();

    // Tell the widget to redraw itself (compresses multiple requests)
    update();
}


void DSPNetGraph::processNodes(DSPNetNode *node, QPoint parentPosition, unsigned int parentChildIndex, unsigned int parentChildCount)
{
    QPoint  nodePosition           = QPoint(0, 0);
    QPoint  targetLeftConnectPos   = QPoint(0, 0);
    QPoint  parentRightConnectPos  = QPoint(0, 0);
    bool    compressChildren       = true;
    
    // Safety, all nodes should be valid
    if (!node)
    {
        return;
    }
    
    // Prepare to process a new tree if we are fed a new head node
    if (parentPosition == QPoint(-1, -1))
    {
        mCurrentTreeHeight  = 0;
        mGraphExtremes      = QPoint(0, 0);
        
        mRenderNodeList->clear();
        mRenderLineList->clear();
        mRenderCompressorList->clear();
        mProcessedNodeList->clear();
    }

    // If this node has already been visited...
    if (mProcessedNodeList->contains(node->getId()))
    {
        // Fetch the already calculated position of this node
        nodePosition = mProcessedNodeList->value(node->getId());
    }
    else
    {
        DSPNetGraphicalNode graphicalNode;
       
        // Calculate the position of this node
        nodePosition.setX(GRAPH_PADDING + (node->getTreeLevel() * (GRAPH_NODE_SPACER_X + NODE_SIZE_X)));
        nodePosition.setY(GRAPH_PADDING + (mCurrentTreeHeight   * (GRAPH_NODE_SPACER_Y + NODE_SIZE_Y)));

        // Add this node to the list of nodes processed
        mProcessedNodeList->insert(node->getId(), nodePosition);

        // Add this node to the list of nodes to draw
        graphicalNode.mIsActive        = node->getIsActive();
        graphicalNode.mIsBypass        = node->getIsBypass();
        graphicalNode.mName            = node->getName().replace(':', ": ");    // Help text wrapping by adding a space after ':'
//MGB   graphicalNode.mName            = node->getName().replace(':', ": ").prepend("[%0us]\n").arg(node->getExclusiveCPUTime());   // Show exclusive CPU time in micro seconds.
        graphicalNode.mPosition        = nodePosition;
        if (mDSPNetTree->getDSPNetNodeHead()->getInclusiveCPUTime())   // May not have CPU information available, avoid divide by zero
        {
            graphicalNode.mInclusiveUsage  = mDSPNetTree->getDSPNetCPUUsage() * ((float)node->getInclusiveCPUTime() / (float)mDSPNetTree->getDSPNetNodeHead()->getInclusiveCPUTime());
            graphicalNode.mExclusiveUsage  = mDSPNetTree->getDSPNetCPUUsage() * ((float)node->getExclusiveCPUTime() / (float)mDSPNetTree->getDSPNetNodeHead()->getInclusiveCPUTime());
        }
        else
        {
            graphicalNode.mInclusiveUsage = 0.0f;
            graphicalNode.mExclusiveUsage = 0.0f;
        }
        for (unsigned int i = 0; i < node->getNumChannels(); i++)
        {
            graphicalNode.mChannelVolumes.append(node->getChannelVolume(i));
        }
        mRenderNodeList->append(graphicalNode);

        /*
            Process the child nodes
        */
        // Create a list of all the child nodes
        QList<DSPNetNode*> childNodeList;
        for (unsigned int i = 0; i < node->getNumInputs(); i++)
        {
            childNodeList.append(node->getInput(i));
        }

        // Don't process any child nodes that have already been set not to draw,
        // NOTE: This happens when nodes are compressed by another parent
        for (int j = 0; j < childNodeList.count(); j++)
        {
            // Has the child been processed?
            if (mProcessedNodeList->contains(childNodeList.at(j)->getId()))
            {
                // If a node has two parents, the first parent processed gets to
                // compress the children, here the current child has been processed
                // so dont compress anything
                compressChildren = false;

                // Has the processed child been set to not draw (pos -1, -1)?
                if (mProcessedNodeList->value(childNodeList.at(j)->getId()) == QPoint(-1, -1))
                {
                    childNodeList.removeAt(j--);
                }
            }
        }

        // If hiding inactive nodes, don't process inactive children
        // NOTE: These children may be processed by another parent, so don't add
        //       them to the processed list here
        if (mShowInactiveInputs == false)
        {
            for (int k = 0; k < childNodeList.count(); k++)
            {
                if (childNodeList[k]->getIsActive() == false)
                {
                    childNodeList.removeAt(k--);
                }
            }
        }

        // If compacting the tree, remove excessive nodes from the list
        // NOTE: These children cannot be processed by another parent, the
        //       first parent gets the right to compress so add them to the
        //       processed list
        int preCompactCount = childNodeList.count();
        if (mShowExcessiveInputs == false && compressChildren == true)
        {
            for (int n = 0; n < childNodeList.count(); n++)
            {
                if (n >= GRAPH_MAX_END_NODES &&
                    n < childNodeList.count() - GRAPH_MAX_END_NODES)
                {
                    // This child (and it's children) will not be processed
                    QStack<DSPNetNode*> nodesNotToDraw;
                    nodesNotToDraw.push(childNodeList[n]);

                    while (!nodesNotToDraw.isEmpty())
                    {
                        DSPNetNode *currentNode = NULL;
                        
                        currentNode = nodesNotToDraw.pop();
                        mProcessedNodeList->insert(currentNode->getId(), QPoint(-1, -1));
                        
                        for (unsigned int p = 0; p < currentNode->getNumInputs(); p++)
                        {
                            nodesNotToDraw.push(currentNode->getInput(p));
                        }
                    }
                    
                    childNodeList.removeAt(n--);
                }
            }
        }

        // Process the remaining nodes, add a gap for a compressor symbol if required
        int uniqueChildren = 0;
        for (int q = 0; q < childNodeList.count(); q++)
        {
            // Add the spacer to hide 2 or more extra nodes
            if (mShowExcessiveInputs == false &&
                compressChildren == true &&
                preCompactCount >= ((2 * GRAPH_MAX_END_NODES) + 1) &&
                q == GRAPH_MAX_END_NODES)
            {
                mCurrentTreeHeight++;

                // Add a "compressor" symbol
                QPoint compressorPosition;
                compressorPosition.setX(nodePosition.x() + NODE_SIZE_X + GRAPH_NODE_SPACER_X);
                compressorPosition.setY(mCurrentTreeHeight * (NODE_SIZE_Y + GRAPH_NODE_SPACER_Y));
                mRenderCompressorList->append(compressorPosition);
            }

            // Count how many child nodes have not been processed by another parent
            if (!(mProcessedNodeList->contains(childNodeList.at(q)->getId())))
            {
                uniqueChildren++;

                // The first unique node is drawn next to the parent, all others are below,
                // non unique (already processed nodes are above)
                if (uniqueChildren > 1)
                {
                    mCurrentTreeHeight++;
                }
            }

            processNodes(childNodeList.at(q), nodePosition, q, childNodeList.count());
        }

        // Update the graph extremes
        if (nodePosition.x() > mGraphExtremes.x())
        {
            mGraphExtremes.setX(nodePosition.x());
        }
        if (nodePosition.y() > mGraphExtremes.y())
        {
            mGraphExtremes.setY(nodePosition.y());
        }
    }

    // Calculate the node connection points
    targetLeftConnectPos.setX(nodePosition.x());
    targetLeftConnectPos.setY(nodePosition.y() + (NODE_SIZE_Y / 2));
    parentRightConnectPos.setX(parentPosition.x() + NODE_SIZE_X);
    parentRightConnectPos.setY(parentPosition.y() + ((NODE_SIZE_Y / ((float)parentChildCount + 1.0f)) * (parentChildIndex + 1)));
     
    // Head node has no parent, only add lines for children
    if (parentPosition != QPoint(-1, -1))
    {
        // Add a line to draw from the parent to the target node
        mRenderLineList->append(QLine(targetLeftConnectPos, parentRightConnectPos));
    }
}


void DSPNetGraph::renderTree(QPainter *painter)
{
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);   
    
    // Draw all the nodes in the list (scale position manually, image is pre-adjusted to correct size)
    foreach (DSPNetGraphicalNode node, *mRenderNodeList)
    {
        QColor  nodeBackColor       = mNodeInactiveColor;
        QPointF nodePosition        = QPointF(node.mPosition.x(), node.mPosition.y()) * mScale;
        QPointF nodePositionInlay   = QPointF(node.mPosition.x() + NODE_DYNAMIC_COLOR_PADDING, node.mPosition.y() + NODE_DYNAMIC_COLOR_PADDING) * mScale;
        QSizeF  nodeSizeInlay       = QSizeF(NODE_SIZE_X - (NODE_DYNAMIC_COLOR_PADDING * 2), NODE_SIZE_Y - (NODE_DYNAMIC_COLOR_PADDING * 2)) * mScale;   
        
        if (node.mIsBypass)
        {
            nodeBackColor = mNodeBypassColor;
        }
        else if (node.mIsActive && mShowCPUUsage)
        {
            float bracketedPercentage = 0.0f;

            // Calculate the percentage this nodes usage is through the range from min usage to max usage, cap value if goes past max or min
            bracketedPercentage = (1 / (mMaxCPUUsage - mMinCPUUsage)) * ((mInclusiveCPUUsage ? node.mInclusiveUsage : node.mExclusiveUsage) - mMinCPUUsage);
            bracketedPercentage = bracketedPercentage < 0 ? 0 : bracketedPercentage;
            bracketedPercentage = bracketedPercentage > 1 ? 1 : bracketedPercentage;            
            
            // Calculate the colour (hue) for the node, fade from green (120 degrees) to red (0 degrees) on the HSV colour wheel        
            nodeBackColor = QColor::fromHsv((1 - bracketedPercentage) * 120, 255, 255);
        }
        else if (node.mIsActive)
        {
            nodeBackColor = mNodeActiveColor;
        }

        // Draw node background color
        painter->fillRect(QRectF(nodePositionInlay, nodeSizeInlay), nodeBackColor);

        if (node.mIsActive && mShowVolumes)
        {
            float volumeBarWidth = nodeSizeInlay.width() / 16.0f;    // Maximum of 16 channels possible

            // Draw volume section background color
            painter->fillRect(QRectF(nodePositionInlay, QSizeF(volumeBarWidth * node.mChannelVolumes.count(), nodeSizeInlay.height())), mNodeVolumeBarBackColor);

            for (int i = 0; i < node.mChannelVolumes.count(); i++)
            {
                float volumeBarHeight   = nodeSizeInlay.height() * node.mChannelVolumes.at(i);
                float volumeBarPosX     = nodePositionInlay.x() + (i * volumeBarWidth); 

                // Draw volume level and righthand dividing line
                painter->fillRect(volumeBarPosX, nodePositionInlay.y() + nodeSizeInlay.height(), volumeBarWidth, -volumeBarHeight, node.mChannelVolumes.at(i) < 1.0f ? mNodeVolumeBarLevelColor : mNodeVolumeBarClippedColor);
                painter->drawLine(volumeBarPosX + volumeBarWidth, nodePositionInlay.y(), volumeBarPosX + volumeBarWidth, nodePositionInlay.y() + nodeSizeInlay.height());
            }
        }

        // Draw node face plate
        painter->drawImage(nodePosition, mNodeFaceImage);
    }

    painter->scale(mScale, mScale);
    painter->setFont(mNodeTextFont);
   
    // Draw the text onto the nodes
    foreach (DSPNetGraphicalNode node, *mRenderNodeList)
    {
        QString displayText;
        
        if (mShowCPUUsage)
        {
            displayText = QString("[%1%]\n%2").arg((mInclusiveCPUUsage ? node.mInclusiveUsage : node.mExclusiveUsage) * 100, 0, 'f', 2).arg(node.mName);
        }
        else
        {
            displayText = node.mName;
        }
        
        painter->setPen(mNodeTextShadowPen);
        painter->drawText(node.mPosition.x() + NODE_TEXT_PADDING, node.mPosition.y() + NODE_TEXT_PADDING + NODE_TEXT_SHADOW_OFFSET, NODE_SIZE_X - (2 * NODE_TEXT_PADDING), NODE_SIZE_Y - (2 * NODE_TEXT_PADDING), Qt::AlignCenter | Qt::TextWordWrap, displayText);

        painter->setPen(mNodeTextActivePen);
        painter->drawText(node.mPosition.x() + NODE_TEXT_PADDING, node.mPosition.y() + NODE_TEXT_PADDING,                           NODE_SIZE_X - (2 * NODE_TEXT_PADDING), NODE_SIZE_Y - (2 * NODE_TEXT_PADDING), Qt::AlignCenter | Qt::TextWordWrap, displayText);
    }

    // Draw all the compressors in the list
    painter->setFont(mCompressorFont);
    painter->setPen(mCompressorPen);
    foreach (QPoint point, *mRenderCompressorList)
    {
        painter->drawText(point.x(), point.y(), NODE_SIZE_X, NODE_SIZE_Y, Qt::AlignCenter, "...");
    }

    // Draw all the lines in the list
    painter->setPen(mLinePen);
    foreach (QLine line, *mRenderLineList)
    {
        painter->drawLine(line);
    }
}
