#pragma once

#include <QGraphicsRectItem>
#include <QGraphicsSceneHoverEvent>
#include <QPixmap>
#include <QRectF>

struct Camera;

class CameraGraphicsItem final : public QGraphicsRectItem
{
public:
    CameraGraphicsItem(Camera* pCamera, int xpos, int ypos, int width, int height, int transparency);
    void paint(QPainter* aPainter, const QStyleOptionGraphicsItem* aOption, QWidget* aWidget) override;

    const Camera* GetCamera() const
    {
        return mCamera;
    }
    
    Camera* GetCamera()
    {
        return mCamera;
    }

    void SetImage(QPixmap image)
    {
        mImages.mCamera = image;
    }

    // Scene-space rect a camera's 640x240 image is drawn into / corresponds to
    // on screen in-game. AO cams sit at a whacky offset inside their (1024x480)
    // grid cell, AE cams cover the top-left 368x240 of their (375x260) cell.
    static QRectF CameraImageSceneRect(const QRectF& cellRect);

    // The "generate background on export" checkbox painted in the top-right
    // corner of empty cameras in the main scene, so it can be toggled in
    // place without opening the Camera Manager. Only cameras with no real
    // image are empty (and only those get the checkbox / can be baked).
    bool IsEmptyCamera() const;

    QRectF GenerateBackgroundCheckBoxRect() const;
    QRectF GenerateBackgroundHitRect() const
    {
        return GenerateBackgroundCheckBoxRect().adjusted(-8, -8, 8, 8);
    }

    QPixmap GetImage()
    {
        return mImages.mCamera;
    }
private:
    void LoadImages();
    void hoverEnterEvent(QGraphicsSceneHoverEvent* aEvent) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent* aEvent) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent* aEvent) override;
    void UpdateCheckBoxHovered(const QPointF& pos);

    Camera* mCamera = nullptr;
    bool mCheckBoxHovered = false;
    struct Images final
    {
        QPixmap mCamera;
    };
    Images mImages;
};
