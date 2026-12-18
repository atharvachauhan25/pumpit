#include "CurveEditorComponent.h"
#include "Curves.h"
#include <algorithm>

CurveEditorComponent::CurveEditorComponent()
{
    // Initialize with a custom standard curve
    points.push_back ({ 0.0f, 0.0f, 0.0f });
    points.push_back ({ 0.2f, 0.5f, 0.0f });
    points.push_back ({ 1.0f, 1.0f, 0.0f });
}

CurveEditorComponent::~CurveEditorComponent()
{
}

juce::Rectangle<float> CurveEditorComponent::getDrawArea() const
{
    return getLocalBounds().toFloat().reduced(14.0f);
}

juce::Point<float> CurveEditorComponent::getPixelFromNorm (juce::Point<float> normPoint) const
{
    auto area = getDrawArea();
    return {
        area.getX() + normPoint.x * area.getWidth(),
        area.getBottom() - normPoint.y * area.getHeight()
    };
}

juce::Point<float> CurveEditorComponent::getNormFromPixel (juce::Point<float> pixelPoint) const
{
    auto area = getDrawArea();
    float nx = (pixelPoint.x - area.getX()) / area.getWidth();
    float ny = (area.getBottom() - pixelPoint.y) / area.getHeight();
    return { std::clamp(nx, 0.0f, 1.0f), std::clamp(ny, 0.0f, 1.0f) };
}

float CurveEditorComponent::getCurveValueAt (float phase) const
{
    if (shapeIndex != 15) return PumpItCurves::getCurveValue(shapeIndex, phase);

    if (points.empty()) return 1.0f;
    if (phase <= points.front().x) return points.front().y;
    if (phase >= points.back().x) return points.back().y;

    for (size_t i = 0; i < points.size() - 1; ++i)
    {
        if (phase >= points[i].x && phase <= points[i+1].x)
        {
            float t = (phase - points[i].x) / (points[i+1].x - points[i].x);
            float tension = points[i].tension;
            if (std::abs(tension) > 0.01f)
            {
                t = (std::exp(t * tension) - 1.0f) / (std::exp(tension) - 1.0f);
            }
            return points[i].y + t * (points[i+1].y - points[i].y);
        }
    }
    return 1.0f;
}

void CurveEditorComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Glassmorphic Card Background
    g.setColour (canvasBgColour);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawLine (bounds.getX() + 10.0f, bounds.getY() + 0.5f,
                bounds.getRight() - 10.0f, bounds.getY() + 0.5f, 1.0f);

    auto drawArea = getDrawArea();
    g.saveState();
    g.reduceClipRegion (drawArea.toNearestInt().expanded (6));

    float startX = drawArea.getX();
    float width = drawArea.getWidth();
    float bottomY = drawArea.getBottom();
    float height = drawArea.getHeight();

    // Precision Studio Beat & Gain Grid
    for (int i = 1; i < 16; ++i)
    {
        float gx = startX + (width * (float) i / 16.0f);
        bool isBeat = (i % 4 == 0);
        g.setColour (juce::Colours::white.withAlpha (isBeat ? 0.08f : 0.025f));
        g.drawLine (gx, drawArea.getY(), gx, bottomY, 1.0f);
    }

    const float gainLevels[3] = { 0.0f, 0.5f, 1.0f };
    const char* gainLabels[3] = { "-inf", "-6dB", "0dB" };
    g.setFont (9.5f);
    for (int i = 0; i < 3; ++i)
    {
        float gy = bottomY - gainLevels[i] * height;
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawLine (startX, gy, startX + width, gy, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        int labelY = (i == 2) ? (int) gy + 2 : (int) gy - 13;
        g.drawText (gainLabels[i], (int) startX + 4, labelY, 32, 12, juce::Justification::centredLeft, false);
    }

    // Draw Oscilloscope
    juce::Path inPath;
    juce::Path outPath;
    
    inPath.startNewSubPath(startX, bottomY);
    outPath.startNewSubPath(startX, bottomY);

    for (int i = 0; i <= width; ++i)
    {
        float phase = (float)i / width;
        int scopeIdx = juce::jlimit(0, 999, (int)(phase * 999));
        
        float inVal = inputScope[scopeIdx];
        float outVal = outputScope[scopeIdx];
        
        float yIn = bottomY - std::min(inVal, 1.0f) * height;
        float yOut = bottomY - std::min(outVal, 1.0f) * height;
        
        inPath.lineTo(startX + i, yIn);
        outPath.lineTo(startX + i, yOut);
    }
    inPath.lineTo(startX + width, bottomY);
    inPath.closeSubPath();
    
    outPath.lineTo(startX + width, bottomY);
    outPath.closeSubPath();

    // Original Audio (Gray fill)
    g.setColour (juce::Colours::white.withAlpha(0.1f));
    g.fillPath (inPath);

    // Compressed Audio (Themed Accent fill)
    g.setColour (accentColour.withAlpha(0.2f)); 
    g.fillPath (outPath);

    // Draw the selected Curve Shape
    juce::Path curvePath;
    juce::Path fillPath;

    for (int i = 0; i <= width; ++i)
    {
        float phase = i / width;
        float curveVal = getCurveValueAt(phase);
        
        // Map 0.0 (silent) to bottom, 1.0 (loud) to top
        float y = bottomY - (curveVal * height);
        
        if (i == 0) 
        {
            curvePath.startNewSubPath(startX + i, y);
            fillPath.startNewSubPath(startX + i, bottomY);
            fillPath.lineTo(startX + i, y);
        }
        else        
        {
            curvePath.lineTo(startX + i, y);
            fillPath.lineTo(startX + i, y);
        }
    }
    
    fillPath.lineTo(startX + width, bottomY);
    fillPath.closeSubPath();

    // Draw Fill
    juce::ColourGradient fillGrad(accentColour.withAlpha(0.45f), startX, drawArea.getY(),
                                  accentColour.withAlpha(0.0f), startX, bottomY, false);
    g.setGradientFill(fillGrad);
    g.fillPath(fillPath);

    // Draw 2-Layer Neon Glow Stroke
    auto cyan = accentColour;
    g.setColour (cyan.withAlpha (0.18f));
    g.strokePath (curvePath, juce::PathStrokeType(6.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (cyan);
    g.strokePath (curvePath, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 2. Draw Playhead Trail and Dot
    if (currentPlayheadPhase >= 0.0f) // always draw if >= 0
    {
        float playheadX = drawArea.getX() + (currentPlayheadPhase * drawArea.getWidth());
        float currentY = drawArea.getBottom() - (getCurveValueAt(currentPlayheadPhase) * drawArea.getHeight());
        
        // Fading trail backwards
        for (int i = 0; i < 40; ++i) 
        {
            float p1 = currentPlayheadPhase - (i * 0.004f);
            float p2 = currentPlayheadPhase - ((i + 1) * 0.004f);
            
            if (p1 < 0.0f) p1 += 1.0f;
            if (p2 < 0.0f) p2 += 1.0f;
            
            if (p2 > p1) continue; 
            
            float x1 = drawArea.getX() + (p1 * drawArea.getWidth());
            float y1 = drawArea.getBottom() - (getCurveValueAt(p1) * drawArea.getHeight());
            float x2 = drawArea.getX() + (p2 * drawArea.getWidth());
            float y2 = drawArea.getBottom() - (getCurveValueAt(p2) * drawArea.getHeight());
            
            float alpha = 0.8f * (1.0f - (i / 40.0f));
            g.setColour (accentColour.withAlpha (alpha));
            g.drawLine (x1, y1, x2, y2, 6.0f);
        }

        // Faint vertical line
        g.setColour (juce::Colours::white.withAlpha(0.15f));
        g.drawLine (playheadX, drawArea.getY(), playheadX, drawArea.getBottom(), 1.0f);

        // Glowing Point
        g.setColour (accentColour.withAlpha(0.6f));
        g.fillEllipse (playheadX - 8.0f, currentY - 8.0f, 16.0f, 16.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (playheadX - 3.0f, currentY - 3.0f, 6.0f, 6.0f);
    }

    // 3. Draw nodes (handles) ONLY in custom mode
    if (shapeIndex == 15)
    {
        // Draw Tension Handles (hollow circles in the middle of each segment)
        for (size_t i = 0; i < points.size() - 1; ++i)
        {
            float midX = (points[i].x + points[i+1].x) * 0.5f;
            float midY = getCurveValueAt(midX);
            auto midP = getPixelFromNorm({midX, midY});
            
            g.setColour (i == draggingSegmentIndex ? juce::Colours::white : juce::Colours::cyan.withAlpha(0.6f));
            g.drawEllipse (midP.x - 4.0f, midP.y - 4.0f, 8.0f, 8.0f, 2.0f);
        }

        // Draw Main Nodes (solid circles)
        for (size_t i = 0; i < points.size(); ++i)
        {
            auto p = getPixelFromNorm({points[i].x, points[i].y});
            g.setColour (i == draggingNodeIndex ? juce::Colours::white : juce::Colours::cyan);
            g.fillEllipse (p.x - 5.0f, p.y - 5.0f, 10.0f, 10.0f);
        }
    }

    g.restoreState();
}

void CurveEditorComponent::resized()
{
}

void CurveEditorComponent::mouseDown (const juce::MouseEvent& e)
{
    if (shapeIndex != 15) return;
    auto clickNorm = getNormFromPixel(e.position);
    
    draggingNodeIndex = -1;
    draggingSegmentIndex = -1;
    for (size_t i = 0; i < points.size(); ++i)
    {
        auto nodePixel = getPixelFromNorm({points[i].x, points[i].y});
        if (nodePixel.getDistanceFrom(e.position) < 10.0f)
        {
            draggingNodeIndex = (int)i;
            break;
        }
    }

    if (draggingNodeIndex == -1)
    {
        // 1. Check if we clicked exactly on a tension handle
        for (size_t i = 0; i < points.size() - 1; ++i)
        {
            float midX = (points[i].x + points[i+1].x) * 0.5f;
            float midY = getCurveValueAt(midX);
            auto midPixel = getPixelFromNorm({midX, midY});
            
            if (midPixel.getDistanceFrom(e.position) < 15.0f)
            {
                draggingSegmentIndex = (int)i;
                dragStartTension = points[i].tension;
                dragStartPixel = e.position;
                break;
            }
        }
        
        // 2. Fallback: clicked the segment area roughly
        if (draggingSegmentIndex == -1)
        {
            for (size_t i = 0; i < points.size() - 1; ++i)
            {
                if (clickNorm.x >= points[i].x && clickNorm.x <= points[i+1].x)
                {
                    draggingSegmentIndex = (int)i;
                    dragStartTension = points[i].tension;
                    dragStartPixel = e.position;
                    break;
                }
            }
        }
    }

    repaint();
}

void CurveEditorComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (shapeIndex != 15) return;
    
    if (draggingNodeIndex >= 0 && draggingNodeIndex < points.size())
    {
        auto norm = getNormFromPixel(e.position);

        // Magnetic snap to 1/16th X grid and 0dB / -6dB / -inf Y grid (unless Alt is held)
        if (! e.mods.isAltDown())
        {
            float gridX = std::round (norm.x * 16.0f) / 16.0f;
            if (std::abs (norm.x - gridX) < 0.02f)
                norm.x = gridX;

            float gridY = std::round (norm.y * 2.0f) / 2.0f;
            if (std::abs (norm.y - gridY) < 0.035f)
                norm.y = gridY;
        }
        
        if (draggingNodeIndex == 0) norm.x = 0.0f;
        if (draggingNodeIndex == points.size() - 1) norm.x = 1.0f;

        if (draggingNodeIndex > 0)
            norm.x = std::max(norm.x, points[draggingNodeIndex - 1].x + 0.01f);
        
        if (draggingNodeIndex < points.size() - 1)
            norm.x = std::min(norm.x, points[draggingNodeIndex + 1].x - 0.01f);

        points[draggingNodeIndex].x = norm.x;
        points[draggingNodeIndex].y = norm.y;
        
        if (onCurveChanged) onCurveChanged();
        repaint();
    }
    else if (draggingSegmentIndex >= 0 && draggingSegmentIndex < points.size() - 1)
    {
        float dy = e.position.y - dragStartPixel.y;
        float tensionDelta = dy * 0.05f; 
        points[draggingSegmentIndex].tension = std::clamp(dragStartTension + tensionDelta, -10.0f, 10.0f);
        
        if (onCurveChanged) onCurveChanged();
        repaint();
    }
}

void CurveEditorComponent::mouseUp (const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    draggingNodeIndex = -1;
    draggingSegmentIndex = -1;
    repaint();
}

void CurveEditorComponent::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (shapeIndex != 15)
    {
        // Copy current preset shape into minimal custom control points, then add a node at the double-click
        points.clear();
        switch (shapeIndex)
        {
            case 0:  points = { {0.0f, 0.0f, -2.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 1:  points = { {0.0f, 0.0f, -5.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 2:  points = { {0.0f, 0.0f,  1.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 3:  points = { {0.0f, 0.0f,  4.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 4:  points = { {0.0f, 0.0f,  0.0f}, {0.97f, 0.97f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 5:  points = { {0.0f, 0.0f,  2.5f}, {0.5f, 0.5f, -2.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 6:  points = { {0.0f, 0.0f, -2.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 7:  points = { {0.0f, 0.0f,  0.0f}, {0.5f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 8:  points = { {0.0f, 0.0f,  0.0f}, {0.25f, 0.0f, 0.0f}, {0.75f, 1.0f, 0.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 9:  points = { {0.0f, 0.0f,  0.0f}, {0.5f, 0.0f, 0.0f}, {0.97f, 0.94f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 10: points = { {0.0f, 0.0f,  0.0f}, {0.25f, 0.0f, 0.0f}, {0.26f, 1.0f, 0.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 11: points = { {0.0f, 0.0f,  0.0f}, {0.5f, 0.0f, 0.0f}, {0.51f, 1.0f, 0.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 12: points = { {0.0f, 0.0f,  6.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 13: points = { {0.0f, 0.0f,  0.0f}, {0.33f, 0.0f, 0.0f}, {0.34f, 0.5f, 0.0f}, {0.66f, 0.5f, 0.0f}, {0.67f, 1.0f, 0.0f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            case 14: points = { {0.0f, 0.0f, -2.5f}, {0.49f, 1.0f, 0.0f}, {0.5f, 0.0f, -2.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
            default: points = { {0.0f, 0.0f, -2.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }; break;
        }

        auto clickNorm = getNormFromPixel(e.position);
        bool tooClose = false;
        for (const auto& pt : points)
        {
            if (std::abs (pt.x - clickNorm.x) < 0.015f)
            {
                tooClose = true;
                break;
            }
        }
        if (! tooClose && clickNorm.x > 0.0f && clickNorm.x < 1.0f)
        {
            for (auto it = points.begin(); it != points.end(); ++it)
            {
                if (it->x > clickNorm.x)
                {
                    points.insert (it, { clickNorm.x, clickNorm.y, 0.0f });
                    break;
                }
            }
        }

        shapeIndex = 15;
        if (onCurveChanged) onCurveChanged();
        if (onSwitchToCustom) onSwitchToCustom();
        repaint();
        return;
    }

    auto clickNorm = getNormFromPixel(e.position);
    for (size_t i = 1; i < points.size() - 1; ++i) 
    {
        auto nodePixel = getPixelFromNorm({points[i].x, points[i].y});
        if (nodePixel.getDistanceFrom(e.position) < 12.0f)
        {
            points.erase(points.begin() + i);
            if (onCurveChanged) onCurveChanged();
            repaint();
            return;
        }
    }

    for (auto it = points.begin(); it != points.end(); ++it)
    {
        if (it->x > clickNorm.x)
        {
            points.insert(it, {clickNorm.x, clickNorm.y, 0.0f});
            if (onCurveChanged) onCurveChanged();
            repaint();
            return;
        }
    }
}
