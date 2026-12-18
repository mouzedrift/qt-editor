#include "CameraGraphicsItem.hpp"
#include <QPen>
#include <QPainter>
#include "Model.hpp"
#include "IGraphicsItem.hpp"

CameraGraphicsItem::CameraGraphicsItem(Camera* pCamera, int xpos, int ypos, int width, int height, int transparency, int pathIdShifted, int predictedCamId, const std::string& levelPrefix) : QGraphicsRectItem(xpos, ypos, width, height), mCamera(pCamera), mPathIdShifted(pathIdShifted), mPredictedCamId(predictedCamId), mLevelPrefix(levelPrefix)
{
    QPen pen;
    pen.setWidth(2);
    pen.setColor(QColor::fromRgb(120, 120, 120));
    setPen(pen);
    setZValue(1.0);
    setAcceptHoverEvents(true);
    LoadImages();
    IGraphicsItem::SetTransparency(this, transparency);
}

QRectF CameraGraphicsItem::CameraImageSceneRect(const QRectF& cellRect)
{
    int offX = 0;
    int offY = 0;
    if (cellRect.width() >= 1024)
    {
        offX = 258;
        offY = 114;
    }

    return QRectF(cellRect.x() + offX, cellRect.y() + offY, 368, 240);
}

bool CameraGraphicsItem::IsEmptyCamera() const
{
    return mCamera && mCamera->mCameraImageandLayers.mCameraImage.empty();
}

QRectF CameraGraphicsItem::GenerateBackgroundCheckBoxRect() const
{
    const qreal kSize = 24;
    const qreal kMargin = 8;
    return QRectF(rect().right() - kMargin - kSize, rect().y() + kMargin, kSize, kSize);
}

void CameraGraphicsItem::UpdateCheckBoxHovered(const QPointF& pos)
{
    const bool hovered = IsEmptyCamera() && GenerateBackgroundHitRect().contains(pos);
    if (hovered != mCheckBoxHovered)
    {
        mCheckBoxHovered = hovered;
        update();
    }
}

void CameraGraphicsItem::hoverEnterEvent(QGraphicsSceneHoverEvent* aEvent)
{
    UpdateCheckBoxHovered(aEvent->pos());
    QGraphicsRectItem::hoverEnterEvent(aEvent);
}

void CameraGraphicsItem::hoverMoveEvent(QGraphicsSceneHoverEvent* aEvent)
{
    UpdateCheckBoxHovered(aEvent->pos());
    QGraphicsRectItem::hoverMoveEvent(aEvent);
}

void CameraGraphicsItem::hoverLeaveEvent(QGraphicsSceneHoverEvent* aEvent)
{
    if (mCheckBoxHovered)
    {
        mCheckBoxHovered = false;
        update();
    }
    QGraphicsRectItem::hoverLeaveEvent(aEvent);
}

void CameraGraphicsItem::paint(QPainter* aPainter, const QStyleOptionGraphicsItem* aOption, QWidget* aWidget)
{
    // Draw the camera image if we have one
    if (!mImages.mCamera.isNull())
    {
        aPainter->drawPixmap(CameraImageSceneRect(rect()).toRect(), mImages.mCamera);
    }

    // Draw the rect outline of the camera
    QGraphicsRectItem::paint(aPainter, aOption, aWidget);

    // Draw the camera name
    if (mCamera && !mCamera->mName.empty())
    {
        aPainter->setBrush(QBrush(QColor::fromRgb(240, 240, 240)));
        aPainter->setPen(Qt::black);
        aPainter->setOpacity(0.8);

        const QRect textRect = QRect(rect().x() + 10, rect().y() + 10, 80, 20);
        aPainter->drawRect(textRect);
        aPainter->drawText(textRect, Qt::AlignCenter, mCamera->mName.c_str());
    }
    else if (mCamera && IsEmptyCamera())
    {
        // Show camera ID for cameras with mId set or baked cameras with predicted ID
        aPainter->setBrush(QBrush(QColor::fromRgb(240, 240, 240)));
        aPainter->setPen(Qt::black);
        aPainter->setOpacity(0.8);

        QString idText;
        if (mCamera->mId != 0)
        {
            idText = QString("ID: %1").arg(mCamera->mId);
        }
        else if (mCamera->mGenerateBackground && mPredictedCamId >= 0)
        {
            // Show predicted full export ID in camera name format (e.g., R1P01C04)
            int fullId = mPathIdShifted + mPredictedCamId;
            int pathId = fullId / 100;
            int camId = fullId % 100;
            QString level = QString::fromStdString(mLevelPrefix);
            idText = QString("%1P%2C%3").arg(level).arg(pathId, 2, 10, QChar('0')).arg(camId, 2, 10, QChar('0'));
        }
        else
        {
            // Completely empty non-baked cameras show nothing (just the checkbox)
            idText = "";
        }

        if (!idText.isEmpty())
        {
            const QRect textRect = QRect(rect().x() + 10, rect().y() + 10, 100, 20);
            aPainter->drawRect(textRect);
            aPainter->drawText(textRect, Qt::AlignCenter, idText);
        }
    }

    // Draw the "generate background on export" checkbox for empty cameras, in
    // the top-right corner of the cell. Clicking it (handled by
    // EditorGraphicsScene) toggles Camera::mGenerateBackground.
    if (IsEmptyCamera())
    {
        aPainter->save();
        aPainter->setOpacity(0.9);

        const QRectF box = GenerateBackgroundCheckBoxRect();
        const bool ticked = mCamera->mGenerateBackground;

        aPainter->setPen(QColor(240, 240, 240));
        const QString label = "Generate background";
        const qreal labelWidth = QFontMetricsF(aPainter->font()).boundingRect(label).width() + 4;
        aPainter->drawText(QRectF(box.left() - 6 - labelWidth, box.y(), labelWidth, box.height()), Qt::AlignRight | Qt::AlignVCenter, label);

        aPainter->setBrush(ticked ? QBrush(QColor(80, 180, 80)) : QBrush(QColor(40, 40, 40)));
        aPainter->setPen(QPen(mCheckBoxHovered ? QColor(255, 255, 255) : QColor(180, 180, 180), mCheckBoxHovered ? 3 : 2));
        aPainter->drawRect(box);

        if (ticked)
        {
            QPen tickPen(Qt::white, 3);
            tickPen.setJoinStyle(Qt::RoundJoin);
            tickPen.setCapStyle(Qt::RoundCap);
            aPainter->setPen(tickPen);
            aPainter->drawLine(box.topLeft() + QPointF(5, 13), box.center() + QPointF(-2, 6));
            aPainter->drawLine(box.center() + QPointF(-2, 6), box.topRight() + QPointF(-5, 5));
        }

        aPainter->restore();
    }
}

void CameraGraphicsItem::LoadImages()
{
    if (mCamera)
    {
        if (!mCamera->mCameraImageandLayers.mCameraImage.empty())
        {
            mImages.mCamera.loadFromData(QByteArray::fromBase64(QByteArray(mCamera->mCameraImageandLayers.mCameraImage.c_str(), static_cast<int>(mCamera->mCameraImageandLayers.mCameraImage.length()))));
        }
    }
}