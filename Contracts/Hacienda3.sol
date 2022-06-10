pragma solidity >= 0.6.6;

interface IERC20 {
    function totalSupply() external view returns (uint);
    function balanceOf(address account) external view returns (uint);
    function transfer(address recipient, uint amount) external returns (bool);
    function allowance(address owner, address spender) external view returns (uint);
    function approve(address spender, uint amount) external returns (bool);
    function transferFrom(
        address sender,
        address recipient,
        uint amount
    ) external returns (bool);
    event Transfer(address indexed from, address indexed to, uint value);
    event Approval(address indexed owner, address indexed spender, uint value);
}


//import the uniswap router
//the contract needs to use swapExactTokensForTokens
//this will allow us to import swapExactTokensForTokens into our contract

interface IUniswapV2Router {
    function getAmountsOut(uint256 amountIn, address[] memory path)
    external
    view
    returns (uint256[] memory amounts);

    function swapExactTokensForTokens(

    //amount of tokens we are sending in
        uint256 amountIn,
    //the minimum amount of tokens we want out of the trade
        uint256 amountOutMin,
    //list of token addresses we are going to trade in.  this is necessary to calculate amounts
        address[] calldata path,
    //this is the address we are going to send the output tokens to
        address to,
    //the last time that the trade is valid for
        uint256 deadline
    ) external returns (uint256[] memory amounts);

    function swapTokensForExactTokens(

    //amount of tokens we are sending in
        uint256 amountOut,
    //the minimum amount of tokens we want out of the trade
        uint256 amountInMax,
    //list of token addresses we are going to trade in.  this is necessary to calculate amounts
        address[] calldata path,
    //this is the address we are going to send the output tokens to
        address to,
    //the last time that the trade is valid for
        uint256 deadline
    ) external returns (uint256[] memory amounts);
}

interface IUniswapV2Pair {
    function token0() external view returns (address);
    function token1() external view returns (address);
    function swap(
        uint256 amount0Out,
        uint256 amount1Out,
        address to,
        bytes calldata data
    ) external;
}

interface IUniswapV2Factory {
    function getPair(address token0, address token1) external returns (address);
}







//Start the contract here.


contract H3 {

    address private QuickswapRouterAddr = 0xa5E0829CaCEd8fFDD4De3c43696c57F7D7A678ff;
    address payable public owner;

    constructor() public {
        owner = payable(msg.sender);
    }

    modifier onlyOwner {
        require(msg.sender == owner);
        _;
    }

    function buy_h(uint ammout_t0, address[] memory path) onlyOwner public {

        address token0 = path[0];
        IUniswapV2Routers router = IUniswapV2Router02(QuickswapRouterAddr);

        IERC20(token0).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823);

        IERC20(token0).transferFrom(msg.sender, address(this), ammout_t0);


        router.swapExactTokensForTokens(ammout_t0, 0, path, address(this), block.timestamp);



    }

    function sell_(address[] memory path) public {

        address token0 = path[0];
        IUniswapV2Router router = IUniswapV2Router02(QuickswapRouterAddr);

        uint balance_t0 = IUniswapV2ERC20(token0).balanceOf(address(this));

        require(balance_t0 > 0, "NB");

        IERC20(token0).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823);

        router.swapExactTokensForTokens(balance_t0, 0, path, owner, block.timestamp);

    }



    function try_sell(address[] memory path) public{

        try returns (uint256[] memory amounts){

        }
    }
}