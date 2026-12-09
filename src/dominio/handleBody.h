/*!
 \file handleBody.h
 \brief The classes Handle and Body implements "bridge" design pattern (also known as
	"handle/body idiom").The class Body was implemented based on the class teCounted
	writed by Ricardo Cartaxo and Gilberto Camara and founded in the geographic library TerraLib.
 \author Prof. Tiago Garcia de Senna Carneiro - UFOP, MG, Brazil

 Adaptacoes feitas pelo grupo no template fornecido (handleBodySemDebug.h):
 - contadores de depuracao de handles e bodies, ativados por DEBUGING, no
   mesmo esquema de SistemaImpl.h; os contadores ficam no componente de
   dominio (ContadorHandleBody) para serem unicos entre as bibliotecas;
 - construtores e destrutor declarados como Handle() e ~Handle(), sem a
   lista de argumentos do template, sintaxe que o C++20 nao aceita.
 O comportamento do template nao foi alterado.
*/

#if ! defined( HANDLE_BODY )
#define HANDLE_BODY

// Contadores ligados por padrao, como em SistemaImpl.h.
// Compile com -DHANDLE_BODY_SEM_DEBUG para desliga-los.
#ifndef HANDLE_BODY_SEM_DEBUG
#define DEBUGING
#endif

#ifdef DEBUGING
#include "contadorHandleBody.h"
#endif

/**
 * \brief
 *
 * The classes Handle and Body implements the "bridge" design pattern (also known as
 * "handle/body idiom").
 *
 */
template <class T>
class Handle
{

public:

	/// constructor
	Handle( ){
		pImpl_ = new T;
        pImpl_->attach();
#ifdef DEBUGING
		ContadorHandleBody::handleCriado();
#endif
	}

	/// Destructor
	virtual ~Handle(){ pImpl_->detach();
#ifdef DEBUGING
		ContadorHandleBody::handleDestruido();
#endif
	}

	/// copy constructor
	Handle( const Handle& hd ):pImpl_( hd.pImpl_ ) { pImpl_->attach();
#ifdef DEBUGING
		ContadorHandleBody::handleCriado();
#endif
	}

	/// assignment operator
	Handle<T>& operator=( const Handle& hd) {
		if (  this != &hd )
		{
			hd.pImpl_->attach();
			pImpl_->detach();
			pImpl_  = hd.pImpl_;
		}
		return *this;
	}
protected:

	/// referencia para a implementacao
	T *pImpl_;
};

/**
 * \brief
 *
 * The class Implementation was implemented based on the class teCounted writed by Ricardo Cartaxo
 * and Gilberto Camara and founded in the geographic library TerraLib.
 */

class Body
{
public:
	/// Constructor: zero references when the object is being built
	Body(): refCount_ ( 0 ){
#ifdef DEBUGING
		ContadorHandleBody::bodyCriado();
#endif
	}


	/// Increases the number of references to this object
	void attach ()	{ refCount_++; }

	/// Decreases the number of references to this object.
	/// Destroy it if there are no more references to it
	void detach (){
		if ( --refCount_ == 0 )	{
			delete this;
#ifdef DEBUGING
			ContadorHandleBody::bodyDestruido();
#endif
		}
	}

	/// Returns the number of references to this object
	int refCount(){ return refCount_; }

	/// Destructor
	virtual ~Body(){}

private:

	/// No copy allowed
	Body(const Body&);

	/// Implementation
	Body& operator=(const Body&){return *this;}

	int refCount_; 	/// the number of references to this class

};

#endif
