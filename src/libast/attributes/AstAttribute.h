#pragma once

#include <optional>
#include <stdexcept>
#include <utility>

namespace ast
{
/**
 * Каждый атрибут AST устанавливается один раз при построении дерева,
 *  после чего он становится доступным для чтения.
 */
template <typename T>
class AstAttribute
{
	std::optional<T> m_value;

public:
	/**
	 * Читает значение атрибута либо бросает исключение, если он не инициализирован.
	 */
	const T& Get() const
	{
		if (!m_value.has_value())
		{
			throw std::logic_error("attribute not set yet");
		}
		return *m_value;
	}

	/**
	 * Инициализирует атрибут либо бросает исключение, если он уже инициализирован.
	 */
	void Init(const T& value)
	{
		if (m_value.has_value())
		{
			throw std::logic_error("attribute cannot be set twice");
		}
		m_value.emplace(value);
	}

	/**
	 * Инициализирует атрибут либо бросает исключение, если он уже инициализирован.
	 */
	void Init(T&& value)
	{
		if (m_value.has_value())
		{
			throw std::logic_error("attribute cannot be set twice");
		}
		m_value.emplace(std::move(value));
	}
};
} // namespace ast
