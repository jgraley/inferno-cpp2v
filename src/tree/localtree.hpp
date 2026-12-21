#ifndef LOCALTREE_HPP
#define LOCALTREE_HPP

#include "node/specialise_oostd.hpp"
#include "node/node.hpp"
#include "tree/type_data.hpp"
#include "tree/cpptree.hpp"
#include "tree/sctree.hpp"

// TODO drop once usages are out of line
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.location.hpp"

#define RENDER_AS_BASE_IN_CPP_ONLY(BASE) \
    string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override \
    { \
		if( policy.permit_inherited_keyword ) \
			return BASE::GetRender(renderer, surround_prod, policy); \
		throw RefuseDueLocal(); /* Produce full explicit node */ \
	} \
	Syntax::Token GetSignifierToken() const override \
	{ \
		throw UnimplementedToken(); \
	}
		

// See #899 about using this macro
#define KEYWORD_AS_BASE_IN_CPP_ONLY(BASE, TOKEN) \
    Syntax::Production GetMyProductionTerminal() const override \
    { \
		return BASE::GetMyProductionTerminal(); \
	} \
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override \
    { \
		return BASE::GetRender(renderer, surround_prod, policy); \
	} \
    string GetKeyword(Policy policy) const override \
    { \
		if( policy.permit_inherited_keyword ) \
			return BASE::GetKeyword(policy); \
		throw UnimplementedKeyword(); /* Produce short-form explicit node */ \
	} \
	Syntax::Token GetSignifierToken() const override \
	{ \
		return TOKEN; \
	}


// Nodes that are only used locally to a transformaiton or sequence of transformtions. All
// this is temporary - these are the first candidates to become soft nodes.
namespace LocalTree {

// From Simple C to SC
struct GlobalsModule : SCTree::Module 
{ 
	NODE_FUNCTIONS_FINAL 
    string GetKeyword( Policy ) const override;		
};


// From LowerControlFlow 
// These work with short-form explicits
struct UncombableSwitch : CPPTree::Switch, CPPTree::Uncombable 
{ 
	NODE_FUNCTIONS_FINAL 
	KEYWORD_AS_BASE_IN_CPP_ONLY(CPPTree::Switch, YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN) 
};


struct UncombableFor : CPPTree::For, CPPTree::Uncombable 
{ 
	NODE_FUNCTIONS_FINAL 
	KEYWORD_AS_BASE_IN_CPP_ONLY(CPPTree::For, YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN) 
};


struct CombableFor : CPPTree::For 
{ 
	NODE_FUNCTIONS_FINAL 
	KEYWORD_AS_BASE_IN_CPP_ONLY(CPPTree::For, YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN) 
};


struct UncombableBreak : CPPTree::Break, CPPTree::Uncombable 
{ 
	NODE_FUNCTIONS_FINAL 
	KEYWORD_AS_BASE_IN_CPP_ONLY(CPPTree::Break, YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN) 
};


struct CombableBreak : CPPTree::Break 
{ 
	NODE_FUNCTIONS_FINAL 
	KEYWORD_AS_BASE_IN_CPP_ONLY(CPPTree::Break, YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN) 
};


// From GenerateStacks
// Requires long-form explicit because no keyword to override
// TODO #902 switch to short-form explicit
struct TempReturnAddress : CPPTree::Instance 
{ 
	NODE_FUNCTIONS_FINAL 
	list<string> RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
};


// From Fall Out
// Requires long-form explicit because no keyword to override and no syntax for specifying state
// TODO #903 for short-form explicit
struct StateLabel : CPPTree::LabelDeclaration
{
    NODE_FUNCTIONS_FINAL 
    RENDER_AS_BASE_IN_CPP_ONLY(CPPTree::LabelDeclaration)
    TreePtr<CPPTree::AssetIdentifier> state;
};


};

#endif
