#include "common.h"
#include <algorithm>
#include <string.h>
#include "gui/Alignment.h"
#include "gui/GraphicsContext.h"
#include "gui/input/InputProvider.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "core/StringUtil.h"
#include "../IRomBrowserController.h"
#include "SearchBottomSheetView.h"

static const char* sKeyRows[] =
{
    "1234567890",
    "QWERTYUIOP",
    "ASDFGHJKL",
    "ZXCVBNM.-"
};

SearchBottomSheetView::SearchBottomSheetView(
    IRomBrowserController* controller, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _controller(controller)
    , _materialColorScheme(materialColorScheme)
    , _titleLabel(Label2DView::CreateShared(72, 16, 12, fontRepository->GetFont(FontType::Medium11)))
    , _queryLabel(Label2DView::CreateShared(240, 16, 63, fontRepository->GetFont(FontType::Medium11)))
    , _helpLabel(Label2DView::CreateShared(240, 16, 40, fontRepository->GetFont(FontType::Medium10)))
{
    _titleLabel->SetText(u"Search");
    AddChildTail(_titleLabel.GetPointer());

    StringUtil::Copy(_query, controller->GetSearchQuery(), sizeof(_query));
    UpdateQueryLabel();
    AddChildTail(_queryLabel.GetPointer());

    _helpLabel->SetText(u"X:Back  Y:Clear  B:Cancel  START:Search");
    AddChildTail(_helpLabel.GetPointer());

    for (int row = 0; row < KeyRowCount; row++)
    {
        const int rowLength = strlen(sKeyRows[row]);
        for (int column = 0; column < KeyColumnCount; column++)
        {
            const int index = row * KeyColumnCount + column;
            _keyLabels[index] = Label2DView::CreateShared(
                24, 16, 1, fontRepository->GetFont(FontType::Medium11));
            _keyLabels[index]->SetHorizontalAlignment(Alignment::Center);
            if (column < rowLength)
            {
                char text[2] = { sKeyRows[row][column], 0 };
                _keyLabels[index]->SetText(text);
            }
            AddChildTail(_keyLabels[index].GetPointer());
        }
    }

    const char16_t* actionText[] = { u"SPACE", u"\u2190 BACK", u"SEARCH" };
    for (u32 i = 0; i < _actionLabels.size(); i++)
    {
        _actionLabels[i] = Label2DView::CreateShared(
            72, 16, 10, fontRepository->GetFont(FontType::Medium11));
        _actionLabels[i]->SetHorizontalAlignment(Alignment::Center);
        _actionLabels[i]->SetText(actionText[i]);
        AddChildTail(_actionLabels[i].GetPointer());
    }
}

void SearchBottomSheetView::Update()
{
    BottomSheetView::Update();
    if (_touchFlashFrames > 0)
    {
        _touchFlashFrames--;
        if (_touchFlashFrames == 0)
        {
            _touchFlashRow = -1;
            _touchFlashColumn = -1;
        }
    }
    _titleLabel->SetPosition(8, _position.y + 3);
    _queryLabel->SetPosition(8, _position.y + 20);
    _helpLabel->SetPosition(8, _position.y + 37);

    for (int row = 0; row < KeyRowCount; row++)
        for (int column = 0; column < KeyColumnCount; column++)
            _keyLabels[row * KeyColumnCount + column]->SetPosition(
                8 + column * 24, _position.y + 55 + row * 18);

    for (u32 i = 0; i < _actionLabels.size(); i++)
        _actionLabels[i]->SetPosition(8 + i * 84, _position.y + 130);
}

void SearchBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    const u32 oldPriority = graphicsContext.SetPriority(1);
    const auto background = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    const auto foreground = _materialColorScheme->onSurface;

    _titleLabel->SetBackgroundColor(background);
    _titleLabel->SetForegroundColor(foreground);
    _queryLabel->SetBackgroundColor(background);
    _queryLabel->SetForegroundColor(foreground);
    _helpLabel->SetBackgroundColor(background);
    _helpLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);

    for (int row = 0; row < KeyRowCount; row++)
    {
        for (int column = 0; column < KeyColumnCount; column++)
        {
            auto& label = _keyLabels[row * KeyColumnCount + column];
            const bool touched = _touchFlashFrames > 0 && row == _touchFlashRow && column == _touchFlashColumn;
            const bool selected = row == _selectedRow && column == _selectedColumn;
            label->SetBackgroundColor(touched ? _materialColorScheme->primary
                : selected ? _materialColorScheme->secondaryContainer : background);
            label->SetForegroundColor(touched ? _materialColorScheme->onPrimary
                : selected ? _materialColorScheme->onSecondaryContainer : foreground);
        }
    }

    for (u32 i = 0; i < _actionLabels.size(); i++)
    {
        const bool touched = _touchFlashFrames > 0 && _touchFlashRow == ActionRow && _touchFlashColumn == (int)i;
        const bool selected = _selectedRow == ActionRow && _selectedColumn == (int)i;
        _actionLabels[i]->SetBackgroundColor(touched ? _materialColorScheme->primary
            : selected ? _materialColorScheme->secondaryContainer : background);
        _actionLabels[i]->SetForegroundColor(touched ? _materialColorScheme->onPrimary
            : selected ? _materialColorScheme->onSecondaryContainer : foreground);
    }

    BottomSheetView::Draw(graphicsContext);
    graphicsContext.SetPriority(oldPriority);
    graphicsContext.ResetClipArea();
}

bool SearchBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
        Close();
    else if (inputProvider.Triggered(InputKey::X))
        Backspace();
    else if (inputProvider.Triggered(InputKey::Y))
        Clear();
    else if (inputProvider.Triggered(InputKey::Start))
        Apply();
    else if (inputProvider.Triggered(InputKey::A))
        ActivateSelected();
    else if (inputProvider.Triggered(InputKey::DpadLeft))
        MoveSelection(-1, 0);
    else if (inputProvider.Triggered(InputKey::DpadRight))
        MoveSelection(1, 0);
    else if (inputProvider.Triggered(InputKey::DpadUp))
        MoveSelection(0, -1);
    else if (inputProvider.Triggered(InputKey::DpadDown))
        MoveSelection(0, 1);
    return true;
}

SharedPtr<View> SearchBottomSheetView::MoveFocus(
    const SharedPtr<View>& currentFocus, FocusMoveDirection direction, View* source)
{
    if (direction == FocusMoveDirection::Left)
        MoveSelection(-1, 0);
    else if (direction == FocusMoveDirection::Right)
        MoveSelection(1, 0);
    else if (direction == FocusMoveDirection::Up)
        MoveSelection(0, -1);
    else if (direction == FocusMoveDirection::Down)
        MoveSelection(0, 1);
    return currentFocus;
}

void SearchBottomSheetView::HandlePenUp(
    const Point& lastTouchPoint, FocusManager& focusManager)
{
    BottomSheetView::HandlePenUp(lastTouchPoint, focusManager);
    const int localY = lastTouchPoint.y - _position.y;
    if (lastTouchPoint.x >= 8 && lastTouchPoint.x < 248 && localY >= 55 && localY < 127)
    {
        const int row = (localY - 55) / 18;
        const int column = (lastTouchPoint.x - 8) / 24;
        if (row >= 0 && row < KeyRowCount && column >= 0 && column < GetColumnCount(row))
        {
            FlashTouchedKey(row, column);
            Activate(row, column);
        }
    }
    else if (localY >= 128 && localY < 154)
    {
        int action = -1;
        if (lastTouchPoint.x >= 8 && lastTouchPoint.x < 80)
            action = 0;
        else if (lastTouchPoint.x >= 92 && lastTouchPoint.x < 164)
            action = 1;
        else if (lastTouchPoint.x >= 176 && lastTouchPoint.x < 248)
            action = 2;
        if (action >= 0)
        {
            FlashTouchedKey(ActionRow, action);
            Activate(ActionRow, action);
        }
    }
}

void SearchBottomSheetView::MoveSelection(int horizontal, int vertical)
{
    if (vertical != 0)
    {
        const int oldRow = _selectedRow;
        _selectedRow += vertical;
        if (_selectedRow < 0)
            _selectedRow = ActionRow;
        else if (_selectedRow > ActionRow)
            _selectedRow = 0;

        if (_selectedRow == ActionRow)
            _selectedColumn = std::min(2, _selectedColumn / 4);
        else if (oldRow == ActionRow)
            _selectedColumn = std::min(GetColumnCount(_selectedRow) - 1, _selectedColumn * 4);
        else
            _selectedColumn = std::min(GetColumnCount(_selectedRow) - 1, _selectedColumn);
    }

    if (horizontal != 0)
    {
        const int count = GetColumnCount(_selectedRow);
        _selectedColumn = (_selectedColumn + horizontal + count) % count;
    }
}

void SearchBottomSheetView::ActivateSelected()
{
    Activate(_selectedRow, _selectedColumn);
}

void SearchBottomSheetView::Activate(int row, int column)
{
    if (row < ActionRow)
        AddCharacter(sKeyRows[row][column]);
    else if (column == 0)
        AddCharacter(' ');
    else if (column == 1)
        Backspace();
    else
        Apply();
}

void SearchBottomSheetView::FlashTouchedKey(int row, int column)
{
    _touchFlashRow = row;
    _touchFlashColumn = column;
    _touchFlashFrames = TouchFlashDuration;
}

int SearchBottomSheetView::GetColumnCount(int row) const
{
    return row == ActionRow ? 3 : strlen(sKeyRows[row]);
}

void SearchBottomSheetView::AddCharacter(char value)
{
    const u32 length = strlen(_query);
    if (length + 1 < sizeof(_query))
    {
        _query[length] = value;
        _query[length + 1] = 0;
        UpdateQueryLabel();
    }
}

void SearchBottomSheetView::Backspace()
{
    const u32 length = strlen(_query);
    if (length > 0)
    {
        _query[length - 1] = 0;
        UpdateQueryLabel();
        if (_query[0] == 0)
            Apply();
    }
}

void SearchBottomSheetView::Clear()
{
    _query[0] = 0;
    UpdateQueryLabel();
    Apply();
}

void SearchBottomSheetView::Apply() { _controller->ApplySearchQuery(_query); }
void SearchBottomSheetView::Close() { _controller->HideSearch(); }

void SearchBottomSheetView::UpdateQueryLabel()
{
    _queryLabel->SetText(_query[0] ? _query : "Type a name...");
}
