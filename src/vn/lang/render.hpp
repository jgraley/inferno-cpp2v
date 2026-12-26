#ifndef RENDER_HPP
#define RENDER_HPP

#include "helpers/transformation.hpp"
#include "uniquify_identifiers.hpp"
#include "helpers/simple_compare.hpp"
#include "tree/misc.hpp"
#include "indenter.hpp"

#include <functional>

namespace CPPTree
{
	class Permission;
	class Identifier;
};

namespace VN 
{
class CompareReplace; 

struct RenderKit 
{	
	RendererInterface *renderer;
};

class Render : public RendererInterface
{
public:	
    Render( string output_x_path_ = string() );
    Render( Syntax::Policy default_policy_, string output_x_path_ = string() );
    
    typedef function<string(Syntax::Production surround_prod, Syntax::Policy policy)> NodeRenderLambda;
	
	bool IsStatemental(TreePtr<Node> node) const;
    
    string RenderToString( shared_ptr<VN::CompareReplace> pattern, bool lowering_for_render );
    void WriteToFile(string s);
    
	static Syntax::Policy GetDefaultPolicy();
	string DoRender( const TreePtrInterface *tpi, 
	                 Syntax::Production surround_prod, 
	                 Syntax::Policy policy ) final;
	string DoRenderPreserve( TreePtr<Node> node, 
							 Syntax::Production surround_prod, 
							 Syntax::Policy policy ) final;
	NodeRenderLambda GetNRLNoDesignation( TreePtr<Node> node, 
										  Syntax::Production node_prod );							 
    string RenderNoDesignation( TreePtr<Node> node, 
								Syntax::Production surround_prod, 
								Syntax::Policy policy );
	string RenderDesignationUsage( TreePtr<Node> node, 
                                   Syntax::Production surround_prod, 
                                   Syntax::Policy policy );
	virtual string OnRefusalToRender( Syntax::Refusal &ex, TreePtr<Node> node, Syntax::Production surround_prod, Syntax::Policy policy );
	string AccomodateInit( TreePtr<Node> node, Syntax::Production node_prod, Syntax::Production surround_prod, Syntax::Policy policy );
	string AccomodateBoot( TreePtr<Node> node, Syntax::Production node_prod, Syntax::Production surround_prod, Syntax::Policy policy );
	string AccomodateSemicolon( TreePtr<Node> node, Syntax::Production node_prod, Syntax::Production surround_prod, Syntax::Policy policy );
	string AccomodateNULL( TreePtr<Node> node, Syntax::Production node_prod, Syntax::Production surround_prod, Syntax::Policy policy );

	virtual string Dispatch( TreePtr<Node> node, Syntax::Production node_prod, Syntax::Production surround_prod, Syntax::Policy policy );

	string RenderShortFormExplicit( const Node *node, Syntax::Policy );
	list<string> PopulateItemStrings( shared_ptr<const Node> node, Syntax::Policy policy );
	string RenderLongFormExplicit( shared_ptr<const Node> node, Syntax::Production surround_prod, Syntax::Policy policy ) final;
	string GetUniqueIdentifierName( TreePtr<Node> id ) const override;

    string DoRenderTypeAndDeclarator( const TreePtrInterface *tpi, string declarator, 
                                      Syntax::Production declarator_prod, Syntax::Production surround_prod, Syntax::Policy policy,
                                      TreePtr<Node> constant ) final;
    string DoRenderTypeAndDeclaratorPreserve( TreePtr<Node> type, string declarator, 
                                              Syntax::Production declarator_prod, Syntax::Production surround_prod, Syntax::Policy policy,
                                              TreePtr<Node> constant ) final;
    string AccomodateBootTypeAndDeclarator( TreePtr<Node> type, string declarator, 
                                            Syntax::Production declarator_prod, Syntax::Production surround_prod, Syntax::Policy policy,
                                            TreePtr<Node> constant );
	virtual string DispatchTypeAndDeclarator( TreePtr<Node> type, string declarator, 
                                              Syntax::Production declarator_prod, Syntax::Production surround_prod, Syntax::Policy policy,
                                              TreePtr<CPPTree::Permission> constant );	

	virtual Syntax::Production GetNodeProduction( TreePtr<Node> node, Syntax::Policy policy ) const;						 
	TreePtr<Node> TryGetScope( TreePtr<Node> node ) const override;
	bool IsDeclared( TreePtr<CPPTree::Identifier> id );
							 
	string RenderMismatchException( string fname, const Mismatch &me );
	const TransKit *GetTransKit() const override;
	string DoRenderSignifier( const Node *node, 
	                     Syntax::Policy policy ) override;

    const Syntax::Policy default_policy;
    TreePtr<Node> context;
    UniquifyNames::NodeToNameMap unique_coupling_names;
    UniquifyNames::LinkSetByNode incoming_links_map;
    const string output_x_path;                                     
    SimpleCompare sc;
    unique_ptr<DefaultTransUtils> utils;
    TransKit trans_kit;
    Indenter indenter;
};
};

#endif

