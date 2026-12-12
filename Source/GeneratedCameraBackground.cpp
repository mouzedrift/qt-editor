#include "GeneratedCameraBackground.hpp"

#include <QBuffer>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <set>

#include "CameraGraphicsItem.hpp"
#include "Model.hpp"

namespace {

// CAM images are always 640x240, no matter the game's grid cell size.
const int kCamImageWidth = 640;
const int kCamImageHeight = 240;

// Editor grid tile size (see EditorGraphicsScene::CreateBackgroundBrush).
const int kGridStepX = 25;
const int kGridStepY = 20;

QRectF CellRect(const Model& model, const Camera& cam)
{
    const MapInfo& mapInfo = model.GetMapInfo();
    return QRectF(cam.mX * mapInfo.mXGridSize, cam.mY * mapInfo.mYGridSize, mapInfo.mXGridSize, mapInfo.mYGridSize);
}

QRectF MapObjectSceneRect(const MapObject& mapObject)
{
    return QRectF(mapObject.XPos(), mapObject.YPos(), mapObject.Width(), mapObject.Height());
}

// Liang-Barsky segment vs rect test (inclusive), so a collision line that only
// clips the corner of a camera still counts as being in that camera.
bool SegmentIntersectsRect(const QLineF& line, const QRectF& rect)
{
    qreal t0 = 0.0;
    qreal t1 = 1.0;
    const qreal dx = line.dx();
    const qreal dy = line.dy();

    const qreal p[4] = { -dx, dx, -dy, dy };
    const qreal q[4] = { line.x1() - rect.left(), rect.right() - line.x1(), line.y1() - rect.top(), rect.bottom() - line.y1() };

    for (int i = 0; i < 4; i++)
    {
        if (p[i] == 0.0)
        {
            if (q[i] < 0.0)
            {
                return false;
            }
        }
        else
        {
            const qreal r = q[i] / p[i];
            if (p[i] < 0.0)
            {
                if (r > t1)
                {
                    return false;
                }
                if (r > t0)
                {
                    t0 = r;
                }
            }
            else
            {
                if (r < t0)
                {
                    return false;
                }
                if (r < t1)
                {
                    t1 = r;
                }
            }
        }
    }
    return true;
}

// Same colours as ResizeableArrowItem::paint so baked lines match the editor.
QColor CollisionTypeColor(const CollisionObject& collision)
{
    const ObjectProperty* pType = PropertyByName("Type", collision.mProperties);
    const std::string type = pType ? pType->mEnumValue : "";

    if (type == "Art")
    {
        return QColor(100, 100, 100, 255);
    }
    if (type.find("Background") != std::string::npos)
    {
        return QColor(150, 150, 75, 255);
    }
    if (type == "Bullet Wall")
    {
        return QColor(255, 70, 70, 255);
    }
    if (type.find("Flying Slig") != std::string::npos)
    {
        return QColor(30, 200, 15, 255);
    }
    if (type.find("Mine Car") != std::string::npos)
    {
        return QColor(190, 70, 255, 255);
    }
    if (type == "Track Line")
    {
        return QColor(0, 215, 215, 255);
    }
    return QColor(255, 255, 100, 255);
}

// Same arrow-head shape as ResizeableArrowItem::shape, head at the X2/Y2 end.
QPainterPath CollisionArrowShape(const CollisionObject& collision)
{
    const QLineF cLine(collision.X2(), collision.Y2(), collision.X1(), collision.Y1());

    const auto kArrowHeadLength = 8;
    const auto kArrowHeadAngle = 32;

    const qreal cLineAngle = cLine.angle();
    QLineF head1 = cLine;
    QLineF head2 = cLine;
    head1.setLength(kArrowHeadLength);
    head1.setAngle(cLineAngle + -kArrowHeadAngle);
    head2.setLength(kArrowHeadLength);
    head2.setAngle(cLineAngle + kArrowHeadAngle);

    QPainterPath mainLine;
    mainLine.moveTo(cLine.p2());
    mainLine.lineTo(cLine.p1());

    QPainterPath headLine1;
    headLine1.moveTo(cLine.p1());
    headLine1.lineTo(head1.p2());

    QPainterPath headLine2;
    headLine2.moveTo(cLine.p1());
    headLine2.lineTo(head2.p2());

    QPainterPathStroker stroker;
    stroker.setWidth(4);

    QPainterPath stroke = stroker.createStroke(mainLine);
    stroke.addPath(stroker.createStroke(headLine1));
    stroke.addPath(stroker.createStroke(headLine2));

    return stroke.simplified();
}

void DrawMapObject(QPainter& painter, const MapObject& mapObject, const QRectF& objectRect)
{
    painter.setPen(QPen(Qt::black, 2, Qt::SolidLine));
    painter.setBrush(Qt::darkGray);
    painter.drawRect(objectRect);

    const auto objectName = QString::fromStdString(mapObject.mObjectStructureType);
    for (int sizeCandidate = 8; sizeCandidate > 1; sizeCandidate--)
    {
        QFont f = painter.font();
        f.setPointSize(sizeCandidate);
        painter.setFont(f);
        QFontMetricsF fm(f);
        const auto textRect = fm.boundingRect(objectRect, Qt::AlignCenter | Qt::TextWrapAnywhere, objectName);
        if (textRect.width() < objectRect.width() && textRect.height() < objectRect.height())
        {
            break;
        }
    }
    painter.drawText(objectRect, Qt::AlignCenter | Qt::TextWrapAnywhere, objectName);
}

std::string ImageToBase64PngString(const QImage& image)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    buffer.close();
    return bytes.toBase64().toStdString();
}

} // namespace

QRectF GeneratedCameraSourceRect(const Model& model, const Camera& cam)
{
    return CameraGraphicsItem::CameraImageSceneRect(CellRect(model, cam));
}

bool CameraNeedsGeneratedBackground(const Model& model, const Camera& cam)
{
    (void)model;
    return cam.mGenerateBackground && cam.mCameraImageandLayers.mCameraImage.empty();
}

QImage RenderGeneratedCameraBackground(const Model& model, const Camera& cam)
{
    const QRectF sourceRect = GeneratedCameraSourceRect(model, cam);

    QImage image(kCamImageWidth, kCamImageHeight, QImage::Format_RGB32);
    image.fill(QColor(50, 50, 50)); // Editor scene background colour

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    // Draw in scene (world) coordinates, like a screenshot of the editor view
    // of this camera, then let the transform squeeze the visible world rect
    // (368x240) into the 640x240 CAM image - the same conversion the game
    // applies to world objects when this camera is on screen.
    // QTransform post-multiplies, so scale first, then translate: this gives
    // device = scale * (world - sourceRect.topLeft()).
    QTransform transform;
    transform.scale(kCamImageWidth / sourceRect.width(), kCamImageHeight / sourceRect.height());
    transform.translate(-sourceRect.x(), -sourceRect.y());
    painter.setTransform(transform);

    // Grid, anchored to absolute scene coordinates like the editor brush.
    {
        painter.setPen(QPen(QColor(80, 80, 80), 1, Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);

        const int firstGridX = static_cast<int>(sourceRect.left() / kGridStepX) * kGridStepX;
        for (qreal x = firstGridX; x <= sourceRect.right(); x += kGridStepX)
        {
            painter.drawLine(x, sourceRect.top(), x, sourceRect.bottom());
        }

        const int firstGridY = static_cast<int>(sourceRect.top() / kGridStepY) * kGridStepY;
        for (qreal y = firstGridY; y <= sourceRect.bottom(); y += kGridStepY)
        {
            painter.drawLine(sourceRect.left(), y, sourceRect.right(), y);
        }
    }

    // Map objects, from every camera (rects can spill over cell borders).
    for (const auto& camera : model.GetCameras())
    {
        for (const auto& mapObject : camera->mMapObjects)
        {
            const QRectF objectRect = MapObjectSceneRect(*mapObject);
            if (objectRect.intersects(sourceRect))
            {
                DrawMapObject(painter, *mapObject, objectRect);
            }
        }
    }

    // Collision lines on top, so they stay visible over object rects.
    for (const auto& collision : model.CollisionItems())
    {
        const QLineF line(collision->X1(), collision->Y1(), collision->X2(), collision->Y2());
        if (!SegmentIntersectsRect(line, sourceRect))
        {
            continue;
        }

        painter.setBrush(CollisionTypeColor(*collision));
        QPen pen(Qt::black, 2, Qt::SolidLine);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
        painter.drawPath(CollisionArrowShape(*collision));
    }

    // Camera border, in image coordinates.
    painter.resetTransform();
    painter.setPen(QPen(QColor(120, 120, 120), 2, Qt::SolidLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(0, 0, kCamImageWidth - 1, kCamImageHeight - 1);

    painter.end();
    return image;
}

GeneratedBackgroundsResult GenerateMissingCameraBackgrounds(Model& model)
{
    GeneratedBackgroundsResult result;

    std::set<int> usedCamIds;
    for (const auto& cam : model.GetCameras())
    {
        const int camId = CamIdFromCamName(cam->mName);
        if (camId >= 0)
        {
            usedCamIds.insert(camId);
        }
        else if (cam->mId != 0)
        {
            usedCamIds.insert(cam->mId % 100);
        }
    }

    // Deterministic allocation order.
    std::vector<Camera*> cameras;
    cameras.reserve(model.GetCameras().size());
    for (const auto& cam : model.GetCameras())
    {
        cameras.push_back(cam.get());
    }
    std::sort(cameras.begin(), cameras.end(), [](const Camera* a, const Camera* b) {
        return a->mY != b->mY ? a->mY < b->mY : a->mX < b->mX;
    });

    const int pathIdShifted = model.GetMapInfo().mPathId * 100;

    for (Camera* pCam : cameras)
    {
        if (!CameraNeedsGeneratedBackground(model, *pCam))
        {
            continue;
        }

        if (pCam->mName.empty())
        {
            int freeCamId = -1;
            for (int i = 0; i < 100; i++)
            {
                if (usedCamIds.find(i) == usedCamIds.end())
                {
                    freeCamId = i;
                    break;
                }
            }
            if (freeCamId == -1)
            {
                result.mSkippedNoFreeCamId++;
                continue;
            }

            usedCamIds.insert(freeCamId);
            pCam->mName = CameraNameFromId(model.GetMapInfo(), freeCamId);
            pCam->mId = pathIdShifted + freeCamId;
        }
        else if (pCam->mId == 0)
        {
            const int camId = CamIdFromCamName(pCam->mName);
            if (camId >= 0)
            {
                pCam->mId = pathIdShifted + camId;
            }
        }

        QImage image = RenderGeneratedCameraBackground(model, *pCam);
        pCam->mCameraImageandLayers.mCameraImage = ImageToBase64PngString(image);

        result.mGeneratedCount++;
    }

    return result;
}

SetGenerateBackgroundCommand::SetGenerateBackgroundCommand(CameraGraphicsItem* pItem)
    : mItem(pItem), mCamera(pItem ? pItem->GetCamera() : nullptr)
{
    mOldValue = mCamera ? mCamera->mGenerateBackground : false;
    mNewValue = !mOldValue;
    setText((mNewValue ? "Generate background on export at " : "Stop generating background on export at ") +
        QString::number(mCamera ? mCamera->mX : 0) + "," + QString::number(mCamera ? mCamera->mY : 0));
}

void SetGenerateBackgroundCommand::redo()
{
    if (mCamera)
    {
        mCamera->mGenerateBackground = mNewValue;
    }
    if (mItem)
    {
        mItem->update();
    }
}

void SetGenerateBackgroundCommand::undo()
{
    if (mCamera)
    {
        mCamera->mGenerateBackground = mOldValue;
    }
    if (mItem)
    {
        mItem->update();
    }
}
