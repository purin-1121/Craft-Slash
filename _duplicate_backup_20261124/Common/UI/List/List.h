//====================================================//
// ファイル名   : Text.h
// 作成者       : 高安瑞貴
//
// 概要 : UIの表クラス
//====================================================//

#pragma once

//====================================================//
// インクルードファイル
//====================================================//
#include <tuple>

#include "Common/UI/Common/UIObject.h"
#include "Common/UI/Bar/Slider.h"
#include "Common/UI/Button/FunctionButton.h"
#include "Common/UI/Button/InputField.h"
#include "Common/UI/Text.h"
#include "Common/UI/Image.h"
#include "Common/Manager/DataManager.h"
#include "Message/InputGroup.h"

//====================================================//
// 宣言
//====================================================//

class Canvas;

template<class... CellTypes>
class List : public UIObject, public InputGroup
{
private:

    static_assert(
        (std::is_base_of_v<UIObject, CellTypes> && ...),
        "各列にはUIObjectを継承した型を指定してください"
    );

    // 列数は指定された型の数から決まる
    static constexpr std::size_t COLUMN_COUNT = sizeof...(CellTypes);

public:

    using Row = std::tuple<std::unique_ptr<CellTypes>...>;

    /// <summary>
    /// コンストラクタ
    /// </summary>
    /// <param name="pos">位置</param>
    /// <param name="colTitle">各列のタイトル</param>
    /// <param name="barX">バーの位置</param>
    /// <param name="displayScale">描画サイズ</param>
    /// <param name="colPos">各列の開始位置</param>
    /// <param name="rowHeight">行の高さ</param>
    /// <param name="cellWidth">各列の幅</param>
    /// <param name="row">表示させる行</param>
    List(SimpleMath::Vector2 pos,
        std::array<std::wstring, COLUMN_COUNT> colTitle,
        float barX, float barSizeX,  SimpleMath::Vector3 displayScale,
		std::array<float, COLUMN_COUNT> colPos,
		float rowHeight, std::array<float, COLUMN_COUNT> cellWidth, 
        std::vector<Row> row
    );

    // デストラクタ
    ~List() override;

    // ---- 基本関数 ---- //
    void Initialize(const GameContext& gameContext) override;
    void Update(const GameContext& gameContext, const float& elapsedTime) override;
    void Render(const GameContext& gameContext, const Camera& camera) override;
    void RenderText() override;
    void Finalize() override;

    // 行の追加
    void AddRow(std::unique_ptr<CellTypes>... cells)
    {
        m_list.emplace_back(std::move(cells)...);
    }

	
	// 列番号と、その列の比較方法を登録する
	template<std::size_t Column, class CompareCell>
	void SetSortButton(CompareCell compare);

private:

    // リスト
    std::vector<Row> m_list;
	std::vector<FunctionButton> m_title;
    // ---- 列 ---- //
    std::array<std::wstring, COLUMN_COUNT> m_colTitle; // 各列のタイトル
    Slider<float> m_scrollBar;          // 表のスクロールバー
	float m_scrollHeight;

	// 背景
	Image m_backGround;

	using Compare = std::function<bool(const Row&, const Row&)>;

	// 並び替え関数
	std::array<Compare, COLUMN_COUNT> m_compare;

};

template<class... CellTypes>
List<CellTypes...>::List(SimpleMath::Vector2 pos,	// 位置
    std::array<std::wstring, COLUMN_COUNT> colTitle,	// 各行のタイトル
    float barX, float barSizeX, SimpleMath::Vector3 displayScale,		// バーの位置、表示サイズ
	std::array<float, COLUMN_COUNT> colPos,				// 列の開始位置
	float rowHeight, std::array<float, COLUMN_COUNT> cellWidth,	// 行の高さ、列の幅
	std::vector<Row> rows	// 行
)
	: UIObject(SimpleMath::Vector3{ pos.x, pos.y, 0.0f })
	, InputGroup(InputManager::GetInstance())
	, m_scrollBar{
		m_scrollHeight, 
		{barX,  pos.y, 0.0f },
		barSizeX, displayScale.y,
		Colors::Blue,
		pos.y + displayScale.y, pos.y + rows.size(),
		pos.y + rows.size(), false
	}
	, m_colTitle{std::move(colTitle)}
	, m_list{std::move(rows)}
	, m_backGround{ pos, SimpleMath::Color{ Colors::DarkBlue }, SimpleMath::Vector2{ displayScale.x, displayScale.y } }
	, m_scrollHeight{}
{
	m_title.reserve(COLUMN_COUNT);
	for (int i = 0; i < COLUMN_COUNT; i++)
	{
		m_title.emplace_back(
			[this, index = i, height = rowHeight]()
			{
				if (!m_compare[index])
					return;

				// 並び替え
				std::sort(m_list.begin(), m_list.end(), m_compare[index]);
				int count = 0;
				for (auto& row : m_list)
				{
					const float y = GetPosition().y + height * count;

					std::apply(
						[y](auto&... cells)
						{
							auto updatePosition = [y](auto& cell)
							{
								if (!cell)
									return;

								auto pos = cell->GetPosition();
								pos.y = y;
								cell->SetPosition(pos);
							};

							(updatePosition(cells), ...);
						},
						row
					);

					++count;
				}
			},
			SimpleMath::Vector3{ colPos[i], pos.y - rowHeight, 0.0f },
			m_colTitle[i],
			this,
			SimpleMath::Vector3{ cellWidth[i], rowHeight, 1.0f }
		);
	}
}

template<class ...CellTypes>
List<CellTypes...>::~List()
{
}

template<class ...CellTypes>
void List<CellTypes...>::Initialize(const GameContext& gameContext)
{
	m_backGround.Initialize(gameContext);
	for (auto& button : m_title)
	{
		button.Initialize(gameContext);
	}
	for (auto& row : m_list)
	{
		std::apply(
			[&](auto&... cells)
			{
				(cells->Initialize(gameContext), ...);
			},
			row
		);
	}
	m_scrollBar.Initialize(gameContext);
}

template<class ...CellTypes>
void List<CellTypes...>::Update(const GameContext& gameContext, const float& elapsedTime)
{
	for (auto& button : m_title)
	{
		button.Update(gameContext, elapsedTime);
	}
	for (auto& row : m_list)
	{
		std::apply(
			[&](auto&... cells)
			{
				(cells->Update(gameContext, elapsedTime), ...);
				(cells->SetOffset({0.0f, m_scrollHeight - GetPosition().y, 0.0f}), ...);
			},
			row
		);
	}

	m_scrollBar.Update(gameContext, elapsedTime);
}

template<class ...CellTypes>
void List<CellTypes...>::Render(const GameContext& gameContext, const Camera& camera)
{
	for (auto& button : m_title)
	{
		button.Render(gameContext, camera);
	}
	for (auto& row : m_list)
	{
		std::apply(
			[&](auto&... cells)
			{
				(cells->Render(gameContext, camera), ...);
			},
			row
		);
	}
}

template<class ...CellTypes>
void List<CellTypes...>::RenderText()
{
	m_backGround.RenderText();
	for (auto& button : m_title)
	{
		button.RenderText();
	}
	for (auto& row : m_list)
	{
		std::apply(
			[&](auto&... cells)
			{
				(cells->RenderText(), ...); 
			},
			row
		);
	}
	m_scrollBar.RenderText();
}

template<class ...CellTypes>
void List<CellTypes...>::Finalize()
{
}

// 列番号と、その列の比較方法を登録する
template<class... CellTypes>
template<std::size_t Column, class CompareCell>
void List<CellTypes...>::SetSortButton(CompareCell compare)
{
    static_assert(Column < COLUMN_COUNT);

    m_compare[Column] =
        [compare](const Row& a, const Row& b)
        {
            return compare(
                *std::get<Column>(a),
                *std::get<Column>(b)
            );
        };
}


